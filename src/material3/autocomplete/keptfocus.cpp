// SPDX-License-Identifier: BSD-3-Clause
#include "autocomplete/keptfocus.h"

#include <QtQuick/QQuickItem>

namespace Material3 {

KeptFocus::KeptFocus(QObject *parent) : QObject(parent) { }

void KeptFocus::giveBack(QQuickItem *item)
{
    if (!item)
        return;
    // the root item of the window is a scope too, the one in which the outermost has the focus
    QQuickItem *outermost = item;
    for (QQuickItem *at = item->parentItem(); at && at->parentItem(); at = at->parentItem()) {
        if (at->isFocusScope())
            outermost = at;
    }
    const QQuickItem *held = outermost;
    while (held && held != item)
        held = held->scopedFocusItem();
    if (held)
        outermost->setFocus(true, Qt::OtherFocusReason);
    else
        item->forceActiveFocus(Qt::OtherFocusReason);
}

} // namespace Material3
