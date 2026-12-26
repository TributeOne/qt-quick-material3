// SPDX-License-Identifier: BSD-3-Clause
#include "springs.h"

#include <QtQml/qqml.h>
#include <QtQuick/QQuickItem>

namespace Material3 {

std::optional<Theme::MotionScheme> Springs::expressiveScheme(const QObject *object)
{
    while (object) {
        // never made here: an object without a Theme has that of what is around it
        if (const auto *theme = qobject_cast<const Theme *>(
                    qmlAttachedPropertiesObject<Theme>(object, false))) {
            if (theme->styleVariant() != Theme::Material3Expressive)
                return std::nullopt;
            return theme->motionScheme();
        }
        // As Theme is handed on (theme/theme.h): an item has the theme of the item it lies
        // in, which need not be the object it is a child of (a delegate of a view, an item
        // made for another object). The item of a popup has that of its popup, whose child it
        // is while it lies in the overlay, and the popup that of the object it belongs to; the
        // content of a window has the window's. A popup is known by its class name, as Theme
        // knows it: its header is not public.
        const QObject *next = object->parent();
        if (const auto *item = qobject_cast<const QQuickItem *>(object)) {
            const bool popupOrWindow = next
                    && (next->inherits("QQuickPopup") || next->isWindowType());
            if (!popupOrWindow && item->parentItem())
                next = item->parentItem();
        }
        object = next;
    }
    return std::nullopt;
}

} // namespace Material3
