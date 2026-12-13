// SPDX-License-Identifier: BSD-3-Clause
#include "fadedin.h"

#include <QtGui/QAccessible>

namespace Material3 {

#ifdef Q_OS_IOS
bool FadedIn::needed = true;
#else
bool FadedIn::needed = false;
#endif

FadedIn::FadedIn(QObject *parent) : QObject(parent) { }

// The first item that is told to assistive technology. Qt drops an event of any other one, since
// only an item with a role of its own has a QAccessibleInterface (Qt 6.11.3:
// qquickaccessiblefactory.cpp, qiosplatformaccessibility.mm).
static QQuickItem *firstAccessible(QQuickItem *item)
{
    if (QAccessible::queryAccessibleInterface(item))
        return item;
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children) {
        if (QQuickItem *found = firstAccessible(child))
            return found;
    }
    return nullptr;
}

void FadedIn::tell(QQuickItem *item)
{
    if (!needed || !item || !QAccessible::isActive())
        return;
    // which one it is does not matter: the whole list is made anew
    QQuickItem *heard = firstAccessible(item);
    if (!heard)
        return;
    QAccessibleEvent event(heard, QAccessible::ObjectShow);
    QAccessible::updateAccessibility(&event);
}

} // namespace Material3
