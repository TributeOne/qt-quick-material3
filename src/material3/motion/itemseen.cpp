// SPDX-License-Identifier: BSD-3-Clause
#include "itemseen.h"

#include <QtQml/qqml.h>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickRenderControl>
#include <QtQuick/QQuickWindow>

namespace Material3 {

bool isSeen(const QQuickItem *item)
{
    if (!item->isVisible() || !item->window())
        return false;
    const QWindow *shownIn = QQuickRenderControl::renderWindowFor(item->window());
    return (shownIn ? shownIn : item->window())->isExposed();
}

bool isInSight(const QQuickItem *item)
{
    if (!isSeen(item))
        return false;
    QRectF rect = item->boundingRect();
    for (const QQuickItem *parent = item->parentItem(); parent; parent = parent->parentItem()) {
        rect = item->mapRectToItem(parent, rect);
        if (parent->clip())
            rect &= parent->clipRect();
        if (rect.isEmpty())
            return false;
        item = parent;
    }
    // the last one is the content item of the window
    return rect.intersects(QRectF(QPointF(), item->window()->size()));
}

// The classes of the views are private, so the attached object is found by the view's meta
// object
void listenToReuse(QQuickItem *listener, const char *slot)
{
    for (QQuickItem *item = listener; item->parentItem(); item = item->parentItem()) {
        QQuickItem *view = item->parentItem()->parentItem();
        if (!view || !view->inherits("QQuickFlickable"))
            continue;
        for (const QMetaObject *type = view->metaObject(); type; type = type->superClass()) {
            const QQmlAttachedPropertiesFunc function = qmlAttachedPropertiesFunction(view, type);
            const QObject *attached =
                    function ? qmlAttachedPropertiesObject(item, function, false) : nullptr;
            if (!attached || attached->metaObject()->indexOfSignal("reused()") < 0)
                continue;
            QObject::connect(attached, SIGNAL(pooled()), listener, slot, Qt::UniqueConnection);
            QObject::connect(attached, SIGNAL(reused()), listener, slot, Qt::UniqueConnection);
            break;
        }
    }
}

} // namespace Material3
