/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#ifndef FCITX5_CLIPBOARDHISTORY_CLIPBOARDHISTORY_H_
#define FCITX5_CLIPBOARDHISTORY_CLIPBOARDHISTORY_H_

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <fcitx-config/configuration.h>
#include <fcitx-config/option.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/handlertable.h>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/key.h>
#include <fcitx/addoninstance.h>
#include <fcitx/addonmanager.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/instance.h>

#include "clipboardentry.h"
#include "historylist.h"

#ifdef ENABLE_X11
#include "xcbclipboard.h"
#endif

namespace fcitx {

constexpr size_t MAX_CLIPBOARD_SIZE = 4000;
constexpr char PASSWORD_MIME_TYPE[] = "x-kde-passwordManagerHint";

FCITX_CONFIGURATION(
    ClipboardHistoryConfig,
    KeyListOption triggerKey{this,
                             "TriggerKey",
                             _("Trigger Key"),
                             {Key("Control+semicolon"),
                              Key("Control+Shift+semicolon")},
                             KeyListConstrain()};
    Option<int, IntConstrain> numOfEntries{this,
                                           "NumberOfEntries",
                                           _("Number of entries"),
                                           20,
                                           IntConstrain(3, 100)};
    Option<bool> persistHistory{this, "PersistHistory",
                                _("Save history to disk"), true};
    Option<int, IntConstrain> clearPasswordAfter{
        this,
        "ClearPasswordAfter",
        _("Seconds before clearing password (0 = never)"),
        30,
        IntConstrain(0, 300)};);

class ClipboardHistoryState;
class ClipboardHistory final : public AddonInstance {
public:
    explicit ClipboardHistory(Instance *instance);
    ~ClipboardHistory() override;

    void reloadConfig() override;
    const Configuration *getConfig() const override { return &config_; }
    void setConfig(const RawConfig &config) override;

    void trigger(InputContext *inputContext);
    void updateUI(InputContext *inputContext);
    auto &factory() { return factory_; }
    const auto &config() const { return config_; }

    void setPrimaryEntry(const std::string &name, ClipboardEntry entry);
    void setClipboardEntry(const std::string &name, const ClipboardEntry &entry);

#ifdef ENABLE_X11
    FCITX_ADDON_DEPENDENCY_LOADER(xcb, instance_->addonManager());
#endif
    FCITX_ADDON_DEPENDENCY_LOADER(clipboard, instance_->addonManager());

private:
#ifdef ENABLE_X11
    void setupXcbClipboard(const std::string &displayName);
#endif
    void refreshClipboardSources(InputContext *inputContext);
    void refreshPasswordTimer();
    void loadHistoryFromDisk();
    void scheduleSaveHistory();
    void saveHistoryToDisk();
    std::string historyFilePath() const;
    bool shouldSkipClipboardEntry(const ClipboardEntry &entry) const;

    Instance *instance_;
    bool historyLoadedFromDisk_ = false;
    std::unique_ptr<EventSourceTime> saveHistoryTimer_;
    std::string lastSavedSnapshot_;
    std::vector<std::unique_ptr<HandlerTableEntry<EventHandler>>> eventHandlers_;
    KeyList selectionKeys_;
    ClipboardHistoryConfig config_;
    FactoryFor<ClipboardHistoryState> factory_;
    ClipboardHistoryList history_;
    ClipboardEntry primary_;
    std::unique_ptr<EventSourceTime> clearPasswordTimer_;

#ifdef ENABLE_X11
    std::unique_ptr<HandlerTableEntryBase> xcbCreatedCallback_;
    std::unique_ptr<HandlerTableEntryBase> xcbClosedCallback_;
    std::unordered_map<std::string, std::unique_ptr<XcbClipboard>> xcbClipboards_;
#endif
};

std::string clipboardHistoryStrip(const std::string &text);

} // namespace fcitx

#endif
