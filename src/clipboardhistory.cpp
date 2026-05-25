/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "clipboardhistory.h"

#ifdef ENABLE_X11
#include <xcb_public.h>
#endif
#include <clipboard_public.h>

#include <filesystem>
#include <fstream>
#include <limits>
#include <unordered_set>

#include <fcitx-config/iniparser.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/log.h>
#include <fcitx-utils/standardpath.h>
#include <fcitx-utils/utf8.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>
#include <fcitx/candidatelist.h>
#include <fcitx/event.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/inputpanel.h>
#include <fcitx/text.h>
#include <fcitx/userinterface.h>

namespace fcitx {

FCITX_DEFINE_LOG_CATEGORY(clipboardhistory_log, "clipboardhistory");

namespace {

constexpr char configFile[] = "conf/clipboardhistory.conf";
constexpr char historyDir[] = "clipboardhistory";
constexpr char historyFileName[] = "history.txt";
constexpr uint64_t oneSecond = 1000000ULL;
constexpr char threeDot[] = "\xe2\x80\xa6";

bool shouldClearPassword(const ClipboardEntry &entry, uint64_t life) {
    if (entry.passwordTimestamp == 0 || life == 0) {
        return false;
    }
    return (entry.passwordTimestamp + life * oneSecond - oneSecond / 2) <=
           now(CLOCK_MONOTONIC);
}

std::string escapeLine(const std::string &text) {
    std::string out;
    out.reserve(text.size());
    for (char c : text) {
        if (c == '\n') {
            out += "\\n";
        } else if (c == '\\') {
            out += "\\\\";
        } else {
            out += c;
        }
    }
    return out;
}

int digitIndexFromKey(const Key &key) {
    if (!key.isDigit()) {
        return -1;
    }
    const auto sym = key.sym();
    if (sym >= FcitxKey_1 && sym <= FcitxKey_9) {
        return static_cast<int>(sym - FcitxKey_1);
    }
    if (sym == FcitxKey_0) {
        return 9;
    }
    if (sym >= FcitxKey_KP_1 && sym <= FcitxKey_KP_9) {
        return static_cast<int>(sym - FcitxKey_KP_1);
    }
    if (sym == FcitxKey_KP_0) {
        return 9;
    }
    return -1;
}

bool unescapeLine(const std::string &line, std::string &out) {
    out.clear();
    out.reserve(line.size());
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            if (line[i + 1] == 'n') {
                out += '\n';
                i++;
            } else if (line[i + 1] == '\\') {
                out += '\\';
                i++;
            } else {
                return false;
            }
        } else {
            out += line[i];
        }
    }
    return utf8::validate(out);
}

} // namespace

class ClipboardHistoryState : public InputContextProperty {
public:
    explicit ClipboardHistoryState(ClipboardHistory *parent) : parent_(parent) {}

    void reset(InputContext *ic) {
        enabled_ = false;
        ic->inputPanel().reset();
        ic->updatePreedit();
        ic->updateUserInterface(UserInterfaceComponent::InputPanel);
    }

    bool enabled_ = false;
    ClipboardHistory *parent_;
};

std::string clipboardHistoryStrip(const std::string &text) {
    if (!utf8::validate(text)) {
        return text;
    }
    std::string result;
    result.reserve(text.size());
    auto iter = text.begin();
    constexpr int maxCharCount = 43;
    int count = 0;
    while (iter != text.end()) {
        auto next = utf8::nextChar(iter);
        if (std::distance(iter, next) == 1) {
            switch (*iter) {
            case '\t':
            case '\b':
            case '\f':
            case '\v':
                result += ' ';
                break;
            case '\n':
                result += "\xe2\x8f\x8e";
            case '\r':
                break;
            default:
                result += *iter;
                break;
            }
        } else {
            result.append(iter, next);
        }
        count++;
        if (count > maxCharCount) {
            result += threeDot;
            break;
        }
        iter = next;
    }
    return result;
}

class ClipboardHistoryCandidateWord : public CandidateWord {
public:
    ClipboardHistoryCandidateWord(ClipboardHistory *parent, std::string str,
                                  bool password)
        : parent_(parent), str_(std::move(str)) {
        Text text;
        if (password) {
            auto length = utf8::length(str_);
            length = std::min<int>(length, 8);
            std::string dot;
            dot.reserve(length * 3);
            while (length != 0) {
                dot += "\xe2\x80\xa2";
                length -= 1;
            }
            text.append(dot);
        } else {
            text.append(clipboardHistoryStrip(str_));
        }
        setText(std::move(text));
    }

    void select(InputContext *inputContext) const override {
        auto *state = inputContext->propertyFor(&parent_->factory());
        inputContext->commitString(str_);
        state->reset(inputContext);
    }

    ClipboardHistory *parent_;
    std::string str_;
};

ClipboardHistory::ClipboardHistory(Instance *instance)
    : instance_(instance),
      factory_([this](InputContext &) { return new ClipboardHistoryState(this); }) {
    instance_->inputContextManager().registerProperty("clipboardHistoryState",
                                                      &factory_);

#ifdef ENABLE_X11
    if (auto *xcbAddon = xcb()) {
        xcbCreatedCallback_ = xcbAddon->call<IXCBModule::addConnectionCreatedCallback>(
            [this](const std::string &name, xcb_connection_t *, int, FocusGroup *) {
                setupXcbClipboard(name);
            });
        xcbClosedCallback_ = xcbAddon->call<IXCBModule::addConnectionClosedCallback>(
            [this](const std::string &name, xcb_connection_t *) {
                xcbClipboards_.erase(name);
            });
        // XCB may already be connected before this addon loads.
        setupXcbClipboard(xcbAddon->call<IXCBModule::mainDisplay>());
    }
#endif

    constexpr KeySym syms[] = {
        FcitxKey_1, FcitxKey_2, FcitxKey_3, FcitxKey_4, FcitxKey_5,
        FcitxKey_6, FcitxKey_7, FcitxKey_8, FcitxKey_9, FcitxKey_0,
    };
    KeyStates states = KeyState::NoState;
    for (auto sym : syms) {
        selectionKeys_.emplace_back(sym, states);
    }

    auto reset = [this](Event &event) {
        auto &icEvent = static_cast<InputContextEvent &>(event);
        auto *state = icEvent.inputContext()->propertyFor(&factory_);
        if (state->enabled_) {
            state->reset(icEvent.inputContext());
        }
    };
    eventHandlers_.emplace_back(instance_->watchEvent(
        EventType::InputContextFocusOut, EventWatcherPhase::Default, reset));
    eventHandlers_.emplace_back(instance_->watchEvent(
        EventType::InputContextReset, EventWatcherPhase::Default, reset));
    eventHandlers_.emplace_back(instance_->watchEvent(
        EventType::InputContextSwitchInputMethod, EventWatcherPhase::Default,
        reset));

    eventHandlers_.emplace_back(instance_->watchEvent(
        EventType::InputContextKeyEvent, EventWatcherPhase::PreInputMethod,
        [this](Event &event) {
            auto &keyEvent = static_cast<KeyEvent &>(event);
            auto *inputContext = keyEvent.inputContext();
            auto *state = inputContext->propertyFor(&factory_);

            // Trigger must run in PreInputMethod: after this phase the active
            // IME (e.g. Lotus) may filter the key and PostInputMethod never runs.
            if (!state->enabled_) {
                if (!keyEvent.isRelease() &&
                    keyEvent.key().checkKeyList(config_.triggerKey.value())) {
                    trigger(inputContext);
                    keyEvent.filterAndAccept();
                }
                return;
            }

            keyEvent.filter();
            if (keyEvent.isRelease()) {
                return;
            }

            auto candidateList = inputContext->inputPanel().candidateList();
            if (!candidateList) {
                return;
            }

            auto updatePanel = [inputContext]() {
                inputContext->updateUserInterface(
                    UserInterfaceComponent::InputPanel);
            };

            int idx = digitIndexFromKey(keyEvent.key());
            if (idx >= 0) {
                keyEvent.accept();
                if (idx < candidateList->size()) {
                    candidateList->candidate(idx).select(inputContext);
                }
                return;
            }

            if (keyEvent.key().check(FcitxKey_Up)) {
                keyEvent.filterAndAccept();
                candidateList->toCursorMovable()->prevCandidate();
                updatePanel();
                return;
            }
            if (keyEvent.key().check(FcitxKey_Down)) {
                keyEvent.filterAndAccept();
                candidateList->toCursorMovable()->nextCandidate();
                updatePanel();
                return;
            }

            if (keyEvent.key().check(FcitxKey_space)) {
                keyEvent.filterAndAccept();
                candidateList->toCursorMovable()->nextCandidate();
                updatePanel();
                return;
            }

            if (keyEvent.key().check(FcitxKey_Return) ||
                keyEvent.key().check(FcitxKey_KP_Enter)) {
                keyEvent.accept();
                if (!candidateList->empty() &&
                    candidateList->cursorIndex() >= 0) {
                    candidateList->candidate(candidateList->cursorIndex())
                        .select(inputContext);
                }
                return;
            }

            if (keyEvent.key().checkKeyList(
                    instance_->globalConfig().defaultPrevPage())) {
                auto *pageable = candidateList->toPageable();
                if (pageable->hasPrev()) {
                    keyEvent.accept();
                    pageable->prev();
                    updatePanel();
                    return;
                }
            }
            if (keyEvent.key().checkKeyList(
                    instance_->globalConfig().defaultNextPage())) {
                keyEvent.filterAndAccept();
                candidateList->toPageable()->next();
                updatePanel();
                return;
            }

            if (keyEvent.key().isModifier() || keyEvent.key().hasModifier()) {
                return;
            }

            if (keyEvent.key().check(FcitxKey_Escape)) {
                keyEvent.accept();
                state->reset(inputContext);
                return;
            }
            if (keyEvent.key().check(FcitxKey_Delete) ||
                keyEvent.key().check(FcitxKey_BackSpace)) {
                keyEvent.accept();
                history_.clear();
                primary_.clear();
                saveHistoryToDisk();
                state->reset(inputContext);
                return;
            }

            keyEvent.accept();
            updateUI(inputContext);
        }));

    clearPasswordTimer_ = instance_->eventLoop().addTimeEvent(
        CLOCK_MONOTONIC, now(CLOCK_MONOTONIC), 0,
        [this](EventSourceTime *, uint64_t) {
            refreshPasswordTimer();
            return true;
        });

    reloadConfig();
}

ClipboardHistory::~ClipboardHistory() = default;

void ClipboardHistory::reloadConfig() {
    readAsIni(config_, configFile);
    refreshPasswordTimer();
    if (!historyLoadedFromDisk_) {
        loadHistoryFromDisk();
        historyLoadedFromDisk_ = true;
    }
    while (static_cast<int>(history_.size()) > *config_.numOfEntries) {
        history_.pop();
    }
}

void ClipboardHistory::setConfig(const RawConfig &config) {
    config_.load(config, true);
    safeSaveAsIni(config_, configFile);
    refreshPasswordTimer();
}

std::string ClipboardHistory::historyFilePath() const {
    return StandardPath::global().userDirectory(StandardPath::Type::PkgData) +
           "/" + historyDir + "/" + historyFileName;
}

void ClipboardHistory::loadHistoryFromDisk() {
    if (!*config_.persistHistory) {
        return;
    }
    std::ifstream in(historyFilePath());
    if (!in) {
        return;
    }
    ClipboardHistoryList loaded;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::string text;
        if (!unescapeLine(line, text) || text.size() > MAX_CLIPBOARD_SIZE) {
            continue;
        }
        loaded.pushFront(ClipboardEntry{.text = std::move(text)});
        while (static_cast<int>(loaded.size()) > *config_.numOfEntries) {
            loaded.pop();
        }
    }
    if (!loaded.empty()) {
        history_ = std::move(loaded);
    }
}

bool ClipboardHistory::shouldSkipClipboardEntry(const ClipboardEntry &entry) const {
    if (entry.text.empty()) {
        return true;
    }
    if (!history_.empty() && history_.front().text == entry.text) {
        return true;
    }
    return false;
}

void ClipboardHistory::scheduleSaveHistory() {
    if (!*config_.persistHistory) {
        return;
    }
    if (!saveHistoryTimer_) {
        saveHistoryTimer_ = instance_->eventLoop().addTimeEvent(
            CLOCK_MONOTONIC, now(CLOCK_MONOTONIC) + 500000, 0,
            [this](EventSourceTime *, uint64_t) {
                saveHistoryToDisk();
                return false;
            });
        return;
    }
    saveHistoryTimer_->setTime(now(CLOCK_MONOTONIC) + 500000);
    saveHistoryTimer_->setOneShot();
    saveHistoryTimer_->setEnabled(true);
}

void ClipboardHistory::saveHistoryToDisk() {
    if (!*config_.persistHistory) {
        return;
    }
    std::string snapshot;
    snapshot.reserve(4096);
    int count = 0;
    const auto &order = history_.order();
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        if (it->passwordTimestamp) {
            continue;
        }
        snapshot += escapeLine(it->text);
        snapshot += '\n';
        if (++count >= *config_.numOfEntries) {
            break;
        }
    }
    if (snapshot == lastSavedSnapshot_) {
        return;
    }
    const auto path = historyFilePath();
    const auto tmpPath = path + ".tmp";
    std::error_code ec;
    std::filesystem::create_directories(
        std::filesystem::path(path).parent_path(), ec);
    {
        std::ofstream out(tmpPath, std::ios::trunc);
        if (!out) {
            return;
        }
        out << snapshot;
        if (!out.good()) {
            std::filesystem::remove(tmpPath, ec);
            return;
        }
    }
    std::filesystem::rename(tmpPath, path, ec);
    if (!ec) {
        lastSavedSnapshot_ = std::move(snapshot);
    }
}

#ifdef ENABLE_X11
void ClipboardHistory::setupXcbClipboard(const std::string &displayName) {
    if (displayName.empty() || xcbClipboards_.count(displayName)) {
        return;
    }
    xcbClipboards_[displayName] =
        std::make_unique<XcbClipboard>(this, displayName);
}
#endif

void ClipboardHistory::refreshClipboardSources(InputContext *inputContext) {
    if (auto *clipAddon = clipboard()) {
        const auto text = clipAddon->call<IClipboard::clipboard>(inputContext);
        if (!text.empty()) {
            setClipboardEntry("", ClipboardEntry{.text = text});
        }
    }
}

void ClipboardHistory::trigger(InputContext *inputContext) {
    refreshClipboardSources(inputContext);
    auto *state = inputContext->propertyFor(&factory_);
    state->enabled_ = true;
    updateUI(inputContext);
}

void ClipboardHistory::updateUI(InputContext *inputContext) {
    inputContext->inputPanel().reset();

    auto candidateList = std::make_unique<CommonCandidateList>();
    candidateList->setPageSize(instance_->globalConfig().defaultPageSize());

    for (const auto &entry : history_) {
        if (candidateList->totalSize() >=
            static_cast<unsigned int>(*config_.numOfEntries)) {
            break;
        }
        candidateList->append<ClipboardHistoryCandidateWord>(
            this, entry.text, entry.passwordTimestamp != 0);
    }

    candidateList->setSelectionKey(selectionKeys_);
    candidateList->setLayoutHint(CandidateLayoutHint::Vertical);

    Text auxUp(_("Clipboard history (↑↓ move, Space next, Enter paste, Esc cancel):"));
    if (candidateList->empty()) {
        inputContext->inputPanel().setAuxDown(Text{_("No clipboard history.")});
    } else {
        candidateList->setGlobalCursorIndex(0);
    }
    inputContext->inputPanel().setCandidateList(std::move(candidateList));
    inputContext->inputPanel().setAuxUp(auxUp);
    inputContext->updatePreedit();
    inputContext->updateUserInterface(UserInterfaceComponent::InputPanel);
}

void ClipboardHistory::setPrimaryEntry(const std::string & /*name*/,
                                       ClipboardEntry entry) {
    if (!utf8::validate(entry.text)) {
        return;
    }
    primary_ = std::move(entry);
    if (primary_.passwordTimestamp) {
        refreshPasswordTimer();
    }
}

void ClipboardHistory::setClipboardEntry(const std::string & /*name*/,
                                         const ClipboardEntry &entry) {
    if (!utf8::validate(entry.text) || entry.text.size() > MAX_CLIPBOARD_SIZE ||
        shouldSkipClipboardEntry(entry)) {
        return;
    }

    if (!history_.pushFront(entry)) {
        history_.moveToTop(entry);
    }
    if (history_.front().passwordTimestamp || entry.passwordTimestamp) {
        history_.front().passwordTimestamp =
            std::max(entry.passwordTimestamp,
                     history_.front().passwordTimestamp);
    }
    while (static_cast<int>(history_.size()) > *config_.numOfEntries) {
        history_.pop();
    }
    if (entry.passwordTimestamp) {
        refreshPasswordTimer();
    }
    scheduleSaveHistory();
}

void ClipboardHistory::refreshPasswordTimer() {
    if (*config_.clearPasswordAfter == 0) {
        clearPasswordTimer_->setEnabled(false);
        return;
    }

    uint64_t minTimestamp = std::numeric_limits<uint64_t>::max();

    if (shouldClearPassword(primary_, *config_.clearPasswordAfter)) {
        primary_.clear();
    } else if (primary_.passwordTimestamp) {
        minTimestamp = std::min(minTimestamp, primary_.passwordTimestamp);
    }

    std::unordered_set<ClipboardEntry> needRemove;
    for (const auto &entry : history_) {
        if (shouldClearPassword(entry, *config_.clearPasswordAfter)) {
            needRemove.insert(entry);
        } else if (entry.passwordTimestamp) {
            minTimestamp = std::min(minTimestamp, entry.passwordTimestamp);
        }
    }
    for (const auto &entry : needRemove) {
        history_.remove(entry);
    }
    scheduleSaveHistory();

    if (minTimestamp != std::numeric_limits<uint64_t>::max()) {
        clearPasswordTimer_->setTime(
            minTimestamp + (oneSecond * (*config_.clearPasswordAfter)));
        clearPasswordTimer_->setOneShot();
        clearPasswordTimer_->setEnabled(true);
    }
}

class ClipboardHistoryModuleFactory : public AddonFactory {
    AddonInstance *create(AddonManager *manager) override {
        return new ClipboardHistory(manager->instance());
    }
};

} // namespace fcitx

FCITX_ADDON_FACTORY(fcitx::ClipboardHistoryModuleFactory);
