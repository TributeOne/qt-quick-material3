// SPDX-License-Identifier: BSD-3-Clause
#include "datepickerdialogbody.h"
#include "textfield/pressoutside.h"

#include <QtQuick/QQuickWindow>

namespace Material3 {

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

void DatePickerDialogBody::hideKeyboard()
{
    const QQuickItem *focused = window() ? window()->activeFocusItem() : nullptr;
    if (focused && focused->flags().testFlag(QQuickItem::ItemAcceptsInputMethod)
        && isAncestorOf(focused) && PressOutside::keyboardClosesFirst())
        PressOutside::hideKeyboard();
}

} // namespace Material3
