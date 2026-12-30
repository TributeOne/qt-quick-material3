// SPDX-License-Identifier: BSD-3-Clause
#include "datepickerdialogbody.h"
#include "textfield/pressoutside.h"

#include <QtQuick/QQuickWindow>

namespace Material3 {

// QQuickItem::widthValid() and heightValid() are for classes made from it
struct SizeOfItem : QQuickItem
{
    static bool hasWidth(const QQuickItem *item) { return (item->*&SizeOfItem::widthValid)(); }
    static bool hasHeight(const QQuickItem *item) { return (item->*&SizeOfItem::heightValid)(); }
};

DatePickerDialogBody::DatePickerDialogBody(QQuickItem *parent) : QQuickItem(parent) { }

void DatePickerDialogBody::setClosing(bool closing)
{
    if (m_pointerMask.isPut() == closing)
        return;
    if (closing)
        m_pointerMask.put(this);
    else
        m_pointerMask.take();
    emit closingChanged();
}

bool DatePickerDialogBody::hasOwnWidth(const QQuickItem *popupItem) const
{
    return popupItem && SizeOfItem::hasWidth(popupItem);
}

bool DatePickerDialogBody::hasOwnHeight(const QQuickItem *popupItem) const
{
    return popupItem && SizeOfItem::hasHeight(popupItem);
}

void DatePickerDialogBody::hideKeyboard()
{
    const QQuickItem *focused = window() ? window()->activeFocusItem() : nullptr;
    if (focused && focused->flags().testFlag(QQuickItem::ItemAcceptsInputMethod)
        && isAncestorOf(focused) && PressOutside::keyboardClosesFirst())
        PressOutside::hideKeyboard();
}

} // namespace Material3
