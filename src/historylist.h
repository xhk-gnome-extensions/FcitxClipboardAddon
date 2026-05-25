/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#ifndef FCITX5_CLIPBOARDHISTORY_HISTORYLIST_H_
#define FCITX5_CLIPBOARDHISTORY_HISTORYLIST_H_

#include <list>
#include <unordered_map>
#include <unordered_set>

#include "clipboardentry.h"

namespace fcitx {

/// LRU-ordered clipboard history (newest at front).
class ClipboardHistoryList {
    using OrderList = std::list<ClipboardEntry>;

public:
    ClipboardHistoryList() = default;
    ClipboardHistoryList(ClipboardHistoryList &&) = default;
    ClipboardHistoryList &operator=(ClipboardHistoryList &&) = default;

    auto begin() { return order_.begin(); }
    auto end() { return order_.end(); }
    auto begin() const { return order_.begin(); }
    auto end() const { return order_.end(); }

    bool empty() const { return order_.empty(); }
    const ClipboardEntry &front() const { return order_.front(); }
    ClipboardEntry &front() { return order_.front(); }

    void clear() {
        dict_.clear();
        order_.clear();
    }

    bool pushFront(const ClipboardEntry &v) {
        if (dict_.count(v)) {
            return false;
        }
        order_.emplace_front(v);
        dict_.insert({v, order_.begin()});
        return true;
    }

    void moveToTop(const ClipboardEntry &v) {
        auto iter = dict_.find(v);
        if (iter == dict_.end()) {
            return;
        }
        if (iter->second != order_.begin()) {
            order_.splice(order_.begin(), order_, iter->second);
        }
    }

    auto size() const { return order_.size(); }

    void pop() {
        dict_.erase(order_.back());
        order_.pop_back();
    }

    bool contains(const ClipboardEntry &v) const { return dict_.count(v) != 0; }

    bool remove(const ClipboardEntry &v) {
        auto iter = dict_.find(v);
        if (iter == dict_.end()) {
            return false;
        }
        order_.erase(iter->second);
        dict_.erase(iter);
        return true;
    }

    const OrderList &order() const { return order_; }

private:
    std::unordered_map<ClipboardEntry, typename OrderList::iterator> dict_;
    OrderList order_;
};

} // namespace fcitx

#endif
