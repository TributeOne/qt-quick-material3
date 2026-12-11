// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the child its ButtonStyleButton
// (button_style_button.dart) aligns in the padded container, and the row of icon and label
// of the buttons' icon constructors (text_button.dart, filled_button.dart,
// outlined_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The content of a button of the style: an icon, a line of text, or the icon before the
// line. Not for apps: a helper of TextButton, FilledButton, OutlinedButton and IconButton,
// which assign it as their contentItem.
//
// The control gives it the room inside its paddings. The content keeps its own size and
// stands in the middle of that room, as the source's Align does
// (button_style_button.dart:565-568), between whole pixels too. With both, the icon comes
// first and the line after a gap, both centered vertically: the Row of the icon
// constructors (text_button.dart:498-504). In a mirrored layout the icon is on the right.
//
// The colors of the line and of the icon follow a change over 200 ms, linearly: the
// source's Material animates its text style (material.dart:471-473) and the button the
// icon theme (button_style_button.dart:578-582), both over kThemeChangeDuration
// (constants.dart:39).
//
// Known deviations from the source: the line is never wrapped or cut; the source's label
// is Flexible and wraps in a button that is too narrow (text_button.dart:502). The gap
// and the icon do not follow a text scale of the system, which the source lets shrink the
// gap (text_button.dart:488-500).
Item {
    id: root

    // The label. Without a text there is no line.
    property string text
    property font font
    // The height of the line in whole pixels (TextStyle.pixelLineHeight)
    property real lineHeight: 0
    property color color: "#00000000"

    // The icon, by its name as Icon has it. Without a name there is no icon.
    property string iconName
    property real iconSize: 0
    property color iconColor: root.color

    // Row.spacing between icon and label (text_button.dart:500)
    property real spacing: 0

    property bool mirrored: false

    // The parts, for measuring and tests: the line of the label and the square of the
    // icon; null where there is none
    readonly property Item labelItem: root.hasLabel ? label : null
    readonly property Item iconItem: root.hasIcon ? icon : null

    readonly property bool hasLabel: root.text !== ""
    readonly property bool hasIcon: root.iconName !== ""
    readonly property real labelWidth: root.hasLabel ? label.implicitWidth : 0
    readonly property real gap: root.hasLabel && root.hasIcon ? root.spacing : 0
    readonly property real rowWidth: (root.hasIcon ? root.iconSize : 0) + root.gap + root.labelWidth
    readonly property real rowX: (root.width - root.rowWidth) / 2

    implicitWidth: root.rowWidth
    implicitHeight: Math.max(root.hasLabel ? root.lineHeight : 0, root.hasIcon ? root.iconSize : 0)

    Icon {
        id: icon

        x: root.mirrored ? root.rowX + root.rowWidth - root.iconSize : root.rowX
        y: (root.height - root.iconSize) / 2
        visible: root.hasIcon
        name: root.iconName
        size: root.iconSize
        color: root.iconColor

        Behavior on color {
            ColorAnimation {
                duration: 200 // constants.dart:39
            }
        }
    }

    // The line of the label and nothing else: as high as the line, the glyphs placed by
    // TextLeading, aligned to its own top (controls/Label.qml)
    Text {
        id: label

        x: root.mirrored ? root.rowX : root.rowX + root.rowWidth - root.labelWidth
        y: (root.height - root.lineHeight) / 2
        width: implicitWidth
        height: root.lineHeight
        visible: root.hasLabel
        // the control has the name
        Accessible.ignored: true
        text: root.text
        textFormat: Text.PlainText
        font: root.font
        color: root.color
        lineHeightMode: Text.FixedHeight
        // a fixed line height has to be above 0, also while there is no line
        lineHeight: Math.max(1, root.lineHeight)
        topPadding: TextLeading.topPadding(label.font, label.lineHeight, label.verticalAlignment)
        bottomPadding: TextLeading.bottomPadding(label.font, label.lineHeight, label.verticalAlignment)

        Behavior on color {
            ColorAnimation {
                duration: 200 // constants.dart:39
            }
        }
    }
}
