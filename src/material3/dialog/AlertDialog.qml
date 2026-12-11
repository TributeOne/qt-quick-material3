// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its AlertDialog (dialog.dart:431) with the
// Material 3 defaults (generated/dialog_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A dialog that tells or asks something: the source's AlertDialog, with an optional icon
// above the title, a text as its content and the actions below.
//
//     AlertDialog {
//         id: dialog
//
//         icon: "delete_outline"
//         title: qsTr("Delete the file?")
//         content: qsTr("It cannot be restored.")
//
//         footer: DialogButtonBox {
//             TextButton { text: qsTr("Cancel"); onClicked: dialog.reject() }
//             TextButton { text: qsTr("Delete"); onClicked: dialog.accept() }
//         }
//     }
//
//     dialog.open()
//
// It is the style's Dialog, which says what the surface, the barrier, the place, the size
// and the keys are, and adds:
// - icon: the name of an icon as Icon has it, 24 pixels, in the middle above the title,
//   which is centered then (dialog.dart:800-826, 849). Empty: no icon.
// - iconColor: the color scheme's secondary (dialog_defaults_m3.g.dart:24)
// - content: a text in bodyMedium and onSurface (dialog_defaults_m3.g.dart:42), which
//   wraps. Empty: no content, and the title has 20 below it (dialog.dart:833).
// title, standardButtons, footer and the signals are Qt's. The source's actions are the
// buttons of the footer (DialogButtonBox). Each of icon, title, content and buttons may be
// missing; the paddings between them follow what is there (DialogHeader, Dialog).
//
// The content is this text and nothing else: the dialog takes no children. A dialog with
// its own content is a Dialog.
//
// For measuring and tests, read-only: background is the surface, iconItem the square of
// the icon, titleItem the lines of the title and contentTextItem the lines of the content;
// each is null where there is none. The buttons are footer.itemAt(i).
//
// Known deviations from the source, beside those of Dialog: icon and content are a name
// and a text where the source takes any widget. Not ported: iconPadding, titlePadding,
// titleTextStyle, contentPadding, contentTextStyle, semanticLabel, scrollable (a content
// that is higher than the window allows is cut off at the lower edge of its room, as in
// the source without scrollable, dialog.dart:399-404).
Dialog {
    id: control

    // The name of the icon above the title
    property string icon
    // iconColor (dialog_defaults_m3.g.dart:24)
    property color iconColor: control.Theme.colorScheme.secondary
    // The text below the title
    property string content

    // The parts, for measuring and tests
    readonly property Item iconItem: (control.header as DialogHeader)?.iconItem ?? null
    readonly property Item contentTextItem: control.content !== "" ? contentLabel : null

    // Without a text the dialog has no content (dialog.dart:860): an empty Label is
    // still one line high
    contentHeight: control.content !== "" ? contentLabel.implicitHeight : 0

    header: DialogHeader {
        dialog: control
        icon: control.icon
        iconColor: control.iconColor
    }

    // contentTextStyle: bodyMedium (dialog_defaults_m3.g.dart:42), in the color of the
    // text theme, onSurface, which Label has
    contentItem: Label {
        id: contentLabel

        visible: control.content !== ""
        text: control.content
        font: control.Theme.textTheme.bodyMedium.font
        lineHeight: control.Theme.textTheme.bodyMedium.pixelLineHeight
        textFormat: Text.PlainText
        // the source's Text wraps unless it is told not to (flutter: widgets/text.dart:67)
        wrapMode: Text.Wrap
    }
}
