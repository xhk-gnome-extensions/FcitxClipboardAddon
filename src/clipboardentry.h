/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#ifndef FCITX5_CLIPBOARDHISTORY_CLIPBOARDENTRY_H_
#define FCITX5_CLIPBOARDHISTORY_CLIPBOARDENTRY_H_

#include <cstdint>
#include <string>

namespace fcitx {

struct ClipboardEntry {
    std::string text;
    uint64_t passwordTimestamp = 0;

    bool operator==(const ClipboardEntry &other) const {
        return text == other.text;
    }

    bool operator!=(const ClipboardEntry &other) const {
        return !(*this == other);
    }

    void clear() {
        passwordTimestamp = 0;
        text.clear();
    }

    bool empty() const { return text.empty(); }
};

} // namespace fcitx

template <>
struct std::hash<fcitx::ClipboardEntry> {
    size_t operator()(const fcitx::ClipboardEntry &entry) const noexcept {
        return std::hash<std::string>()(entry.text);
    }
};

#endif
