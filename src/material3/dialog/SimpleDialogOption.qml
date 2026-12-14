// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its SimpleDialogOption (dialog.dart:1056).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// One of the choices of a SimpleDialog:
//
//     SimpleDialogOption {
//         text: qsTr("Newest first")
//         onClicked: dialog.close()
//     }
//
// It is the source's InkWell around a padding (dialog.dart:1080-1086): as wide as the dialog, 8
// above and below and 24 to the left and the right, which are Qt's paddings here. clicked() is
// the source's onPressed. The option does not close the dialog, as in the source; the app does.
//
// text is a line in the font of the dialog, bodyMedium, that wraps. The source takes any widget;
// here contentItem may be another item, a row with an icon, say. text is then no longer shown
// and is the name for assistive technology.
//
// The focus comes from the keyboard only, and Space, Return and Enter click. For assistive
// technology it is a button with text as its name.
//
// For measuring and tests, read-only: labelItem is the text, null with a contentItem of the
// app's.
//
// enabled: false is the source's onPressed: null: no click, no ink, and the same look, since
// the source has no color for it.
T.AbstractButton {
    id: control

    readonly property Item labelItem: control.contentItem as Label

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    // dialog.dart:1083
    horizontalPadding: 24
    verticalPadding: 8

    // The source's InkWell takes the focus from the keyboard, not from a tap
    focusPolicy: Qt.TabFocus

    // Space comes from the template
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    // A word still being composed is in a text field's text before clicked()
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    // The ink in the theme's colors, as the source's bare InkWell has it, from the first
    // hover, focus or press on
    background: ListTileSurface {
        control: control
        hovered: sensor.hovered
    }

    contentItem: Label {
        id: label

        // the option has the name; without this iOS is told of two elements
        Accessible.ignored: true
        text: control.text
        textFormat: Text.PlainText
        // the source's Text wraps unless it is told not to (flutter: widgets/text.dart:67)
        wrapMode: Text.Wrap
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round
        // itself where the text inherits the mirroring.
        horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
    }
}
