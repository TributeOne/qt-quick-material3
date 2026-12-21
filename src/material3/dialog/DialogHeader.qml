// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the icon and the title of its AlertDialog
// (dialog.dart:800-857) with the Material 3 defaults (generated/dialog_defaults_m3.g.dart).
// Lines of the Flutter framework (https://github.com/flutter/flutter) were read at 3.41.7,
// not at the pinned 3.47.9.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// What stands above the content of a dialog of the style: the title, and above it the
// icon of an AlertDialog. Not for apps: the header of Dialog and AlertDialog, which may
// change with them at any time.
//
// The paddings are the source's and depend on what else the dialog has:
// - the icon: 24 to the left, above and to the right; below it 16 with a title, nothing
//   without a title but with content, otherwise 24 (dialog.dart:800-812)
// - the title: 24 to the left and the right; above it 24, or nothing below an icon; below
//   it nothing with content and 20 without (dialog.dart:829-835)
//
// A dialog has content when its content area has a child or an implicit height. Without
// a title and without an icon the header is hidden, and the dialog gives it no room.
//
// The title wraps and is as wide as the dialog allows; its lines begin at the start edge,
// and are centered below an icon (dialog.dart:849).
//
// The paddings to the sides and the one above the first part are times paddingScale, the
// dialog's (dialog.dart:815-821, 838-846); those below stay.
Item {
    id: root

    // The dialog, for its title and for what it has as content
    required property T.Dialog dialog
    // Its titleTextStyle, for the font and the height of the lines
    required property textStyle titleStyle
    // Its paddingScale (Dialog.qml)
    required property real paddingScale

    // The icon, by its name as Icon has it. Without a name there is no icon.
    property string icon
    property color iconColor: "#00000000"

    // The parts, for measuring and tests: the lines of the title and the square of the
    // icon; null where there is none
    readonly property Item titleItem: root.hasTitle ? titleLabel : null
    readonly property Item iconItem: root.hasIcon ? iconGlyph : null

    readonly property bool hasTitle: root.dialog.title !== ""
    readonly property bool hasIcon: root.icon !== ""
    readonly property bool hasContent: root.dialog.contentChildren.length > 0 || root.dialog.implicitContentHeight > 0

    // dialog.dart:803-811, the top scaled (dialog.dart:819)
    readonly property real iconHeight: root.hasIcon ? 24 * root.paddingScale + iconGlyph.height + (root.hasTitle ? 16 : root.hasContent ? 0 : 24) : 0
    // dialog.dart:831, 833, the top scaled without an icon (dialog.dart:842-844)
    readonly property real titleTop: root.hasIcon ? 0 : 24 * root.paddingScale
    readonly property real titleBottom: root.hasContent ? 0 : 20
    readonly property real titleHeight: root.hasTitle ? root.titleTop + titleLabel.implicitHeight + root.titleBottom : 0

    // The header has a title or an icon. Not visible itself, which is false in a closed
    // dialog too: the implicit size is the same before open() as while the dialog is open.
    readonly property bool shown: root.hasTitle || root.hasIcon

    // The widest child in one line, as the source's IntrinsicWidth asks for it
    // (dialog.dart:930), with 24 to the left and the right (dialog.dart:801, 803, 830, 832),
    // scaled (dialog.dart:817-818, 840-841)
    implicitWidth: root.shown ? Math.max(root.hasTitle ? titleLabel.implicitWidth : 0, root.hasIcon ? iconGlyph.width : 0) + 48 * root.paddingScale : 0
    implicitHeight: root.shown ? root.iconHeight + root.titleHeight : 0
    visible: root.shown

    Icon {
        id: iconGlyph

        // The column stretches the icon's box to the dialog's width (dialog.dart:932-933)
        // and the icon stands in its middle (flutter: widgets/icon.dart:354), between
        // whole pixels too
        x: (root.width - iconGlyph.width) / 2
        y: 24 * root.paddingScale // dialog.dart:802, 819
        visible: root.hasIcon
        name: root.icon
        // size: the icon theme's 24 (flutter: widgets/icon_theme_data.dart:52); the dialog
        // sets the color only (dialog.dart:823)
        color: root.iconColor
    }

    Label {
        id: titleLabel

        x: 24 * root.paddingScale // dialog.dart:830, 840
        y: root.iconHeight + root.titleTop
        // The dialog's width, which the header gets from Qt as well, but only after the
        // content: a title that wrapped anew then would change the dialog's implicitHeight
        // while the dialog lays itself out for it, a binding loop
        width: root.dialog.width - 48 * root.paddingScale // dialog.dart:830, 832, 840-841
        visible: root.hasTitle
        // the dialog has the title as its name
        Accessible.ignored: true
        text: root.dialog.title
        textFormat: Text.PlainText
        // in the color of the text theme, onSurface, which Label has
        font: root.titleStyle.font
        lineHeight: root.titleStyle.pixelLineHeight
        // the source's Text wraps unless it is told not to (flutter: widgets/text.dart:67)
        wrapMode: Text.Wrap
        // dialog.dart:849. TextAlign.start, by the layout and not by the letters. Qt turns
        // the side round itself where the text inherits the mirroring.
        horizontalAlignment: root.hasIcon ? Text.AlignHCenter : root.dialog.mirrored && !titleLabel.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
    }
}
