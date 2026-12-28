// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>

namespace Material3 {

// For an item that is about to be hidden since it has been scrolled out of sight: takes the focus
// away from what is in it. A hidden item keeps the focus in Qt, and a text field the on-screen
// keyboard.
inline void giveUpFocus(QQuickItem *item)
{
    QQuickItem *focused = item->window() ? item->window()->activeFocusItem() : nullptr;
    if (!focused || (focused != item && !item->isAncestorOf(focused)))
        return;
    // the outermost scope in the item, which still knows its own one when it is back
    QQuickItem *holder = focused;
    for (QQuickItem *at = focused; at && at != item->parentItem(); at = at->parentItem()) {
        if (at->isFocusScope())
            holder = at;
    }
    holder->setFocus(false, Qt::OtherFocusReason);
}

} // namespace Material3
