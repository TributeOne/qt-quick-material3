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
// above the title, a text or an item as its content and the actions below.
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
// - contentContent: an item in place of that text, a TextField for example; the source's
//   content is a widget (dialog.dart:594):
//
//       AlertDialog {
//           title: qsTr("Rename")
//           contentContent: TextField { labelText: qsTr("Name") }
//       }
//
//   Where both are set, the item wins and content is not shown, as with titleContent of a
//   ListTile. The dialog makes the item its child and places it where the text would be,
//   with the text's paddings (dialog.dart:860-882), and sets its size: as wide as the room
//   between them and as high as its implicitHeight. Its implicitWidth counts for the width
//   of the dialog (IntrinsicWidth, dialog.dart:930-936). An item that is replaced, or
//   taken away with null, is no child any more.
//
// title, standardButtons, footer and the signals are Qt's. The source's actions are the
// buttons of the footer (DialogButtonBox). Each of icon, title, content and buttons may be
// missing; the paddings between them follow what is there (DialogHeader, Dialog).
//
// The content is this text or this item: the dialog takes no children. A dialog with
// several children of its own is a Dialog.
//
// For measuring and tests, read-only: background is the surface, iconItem the square of
// the icon, titleItem the lines of the title and contentTextItem the lines of the content,
// null also where contentContent takes their place; each is null where there is none. The
// buttons are footer.itemAt(i).
//
// Known deviations from the source, beside those of Dialog: icon is a name where the source
// takes any widget, and a text an app puts into contentContent has the color of its own
// type, where the source's DefaultTextStyle hands on the color too (dialog.dart:879-880):
// the style's Label has onSurface, a bare Text does not. Not ported: iconPadding,
// titlePadding, contentPadding, contentTextStyle, semanticLabel, scrollable.
// A content that is higher than the window allows is not scrolled, as in the source without
// scrollable, which asks for a scroll view in the content (dialog.dart:399-404, 585-587):
// the lines of a text are cut off at the lower edge of their room, an item is as high as
// that room at most. An item that is to scroll is a Flickable with an implicitHeight.
Dialog {
    id: control

    // The name of the icon above the title
    property string icon
    // iconColor (dialog_defaults_m3.g.dart:24)
    property color iconColor: control.Theme.colorScheme.secondary
    // The text below the title
    property string content
    // An item in place of that text
    property Item contentContent: null

    // The parts, for measuring and tests
    readonly property Item iconItem: (control.header as DialogHeader)?.iconItem ?? null
    readonly property Item contentTextItem: contentLabel.showsText ? contentLabel : null

    // Without a text and an item the dialog has no content (dialog.dart:860): an empty
    // Label is still one line high
    contentWidth: control.contentContent?.implicitWidth ?? contentLabel.implicitWidth
    contentHeight: control.contentContent?.implicitHeight ?? (contentLabel.showsText ? contentLabel.implicitHeight : 0)

    header: DialogHeader {
        dialog: control
        titleStyle: control.titleTextStyle
        paddingScale: control.paddingScale
        icon: control.icon
        iconColor: control.iconColor
    }

    // contentTextStyle: bodyMedium (dialog_defaults_m3.g.dart:42), in the color of the
    // text theme, onSurface, which Label has. An item in place of the text is its child,
    // and it shows no text then.
    contentItem: Label {
        id: contentLabel

        readonly property bool showsText: control.contentContent === null && control.content !== ""
        // The item that was made a child, to let go of it when another takes its place
        property Item adopted: null

        function adopt() {
            const item = control.contentContent;
            if (contentLabel.adopted !== item && contentLabel.adopted !== null && contentLabel.adopted.parent === contentLabel)
                contentLabel.adopted.parent = null;
            contentLabel.adopted = item;
            if (item !== null)
                item.parent = contentLabel;
        }

        visible: contentLabel.showsText || control.contentContent !== null
        text: contentLabel.showsText ? control.content : ""
        font: control.Theme.textTheme.bodyMedium.font
        lineHeight: control.Theme.textTheme.bodyMedium.pixelLineHeight
        textFormat: Text.PlainText
        // the source's Text wraps unless it is told not to (flutter: widgets/text.dart:67)
        wrapMode: Text.Wrap
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round
        // itself where the text inherits the mirroring.
        horizontalAlignment: control.mirrored && !contentLabel.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft

        Component.onCompleted: contentLabel.adopt()

        Connections {
            function onContentContentChanged() {
                contentLabel.adopt();
            }

            target: control
        }

        Binding {
            target: control.contentContent
            property: "width"
            value: contentLabel.width
        }

        // Flexible (dialog.dart:925): as high as it asks to be, at most the room that the
        // title and the actions leave
        Binding {
            target: control.contentContent
            property: "height"
            value: Math.min(control.contentContent?.implicitHeight ?? 0, contentLabel.height)
        }
    }
}
