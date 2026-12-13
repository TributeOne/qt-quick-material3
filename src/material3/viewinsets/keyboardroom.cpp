// SPDX-License-Identifier: BSD-3-Clause
#include "keyboardroom.h"

#include <QtQuick/QQuickItem>

namespace Material3 {

KeyboardRoom::KeyboardRoom(QObject *parent) : QObject(parent) { }

KeyboardRoom *KeyboardRoom::qmlAttachedProperties(QObject *object)
{
    return new KeyboardRoom(object);
}

void KeyboardRoom::setMade(bool made)
{
    if (m_made == made)
        return;
    m_made = made;
    emit madeChanged();
}

bool KeyboardRoom::madeFor(const QQuickItem *item)
{
    for (; item; item = item->parentItem()) {
        // A popup is no item: its item, the one that lies in the overlay, is its child
        // object (Qt 6.11.3: QQuickPopupItem::QQuickPopupItem())
        const QObject *popup = item->parent();
        if (!popup || popup->isQuickItemType() || popup->isWindowType())
            continue;
        const auto *room = qobject_cast<const KeyboardRoom *>(
                qmlAttachedPropertiesObject<KeyboardRoom>(popup, false));
        if (room && room->isMade())
            return true;
    }
    return false;
}

} // namespace Material3
