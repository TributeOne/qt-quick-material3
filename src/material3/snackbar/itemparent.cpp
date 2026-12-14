// SPDX-License-Identifier: BSD-3-Clause
#include "itemparent.h"

#include <QtQuick/QQuickWindow>

namespace Material3 {

ItemParent::ItemParent(QObject *parent) : QObject(parent) { }

void ItemParent::setParentItem(QQuickItem *item)
{
    m_given = true;
    if (m_parentItem == item)
        return;
    m_parentItem = item;
    emit parentChanged();
}

// An object among the children of an item has the item as its QObject parent, one that is the value
// of a property the object with the property: the nearest item above it
void ItemParent::componentComplete()
{
    if (m_given)
        return;
    for (QObject *above = QObject::parent(); above; above = above->parent()) {
        auto *item = qobject_cast<QQuickItem *>(above);
        if (!item) {
            if (auto *window = qobject_cast<QQuickWindow *>(above))
                item = window->contentItem();
        }
        if (!item)
            continue;
        m_parentItem = item;
        emit parentChanged();
        return;
    }
}

} // namespace Material3
