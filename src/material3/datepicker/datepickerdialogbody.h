// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "dialog/pointermask.h"

#include <QtQml/qqmlregistration.h>
#include <QtQuick/QQuickItem>

namespace Material3 {

// What is in a DatePickerDialog, while it is open. Not for apps.
//
// While the dialog closes nothing in it is found under the pointer, as the source's route ignores
// pointers on its content while it runs backwards (flutter 3.47.9: widgets/routes.dart:1223-1225).
// Dialog.qml does so for the buttons of a DialogButtonBox, and these are in none.
class DatePickerDialogBody : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(bool closing READ isClosing WRITE setClosing NOTIFY closingChanged FINAL)
    QML_ELEMENT

public:
    explicit DatePickerDialogBody(QQuickItem *parent = nullptr);

    bool isClosing() const { return m_pointerMask.isPut(); }
    void setClosing(bool closing);

    // Before the dialog closes on iOS, while an input in it has the focus: once Qt has taken the
    // focus from it, the keyboard goes later (Dialog.qml, PressOutside)
    Q_INVOKABLE void hideKeyboard();

    // Whether the width or the height of a popup is one that an app has set and not the implicit
    // one, by the popup's own item, which tells no change of that. Not for a binding: see where the
    // dialog asks.
    Q_INVOKABLE bool hasOwnWidth(const QQuickItem *popupItem) const;
    Q_INVOKABLE bool hasOwnHeight(const QQuickItem *popupItem) const;

signals:
    void closingChanged();

private:
    PointerMask m_pointerMask;
};

} // namespace Material3
