// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Controls

// The gallery's combo box, Qt's Basic one (docs/decisions/0007) with its choice in a plain
// text. Qt's own shows it in a text field, also when nothing can be typed. Up to Qt 6.11.3
// such a field reads the pasteboard when another app has changed it, and at every tap on the
// box; iOS then asks whether the app may paste, and the app stands still until the answer.
// A text reads nothing. main.cpp has the other half, for the text fields. Both are to be
// removed with the Qt version that has the fix (QTBUG-149610, qtdeclarative 7d0a433a9d).
ComboBox {
    id: control

    contentItem: Text {
        leftPadding: 13
        rightPadding: 1
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        text: control.displayText
        font: control.font
        color: control.palette.buttonText
    }
}
