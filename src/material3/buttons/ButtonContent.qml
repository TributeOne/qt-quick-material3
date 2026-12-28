// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the child its ButtonStyleButton
// (button_style_button.dart) aligns in the padded container, and the row of icon and label
// of the buttons' icon constructors (text_button.dart, filled_button.dart,
// outlined_button.dart, elevated_button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The content of a button of the style: an icon, a label, or the icon before or after the
// label.
// Not for apps: a helper of TextButton, FilledButton, OutlinedButton, ElevatedButton,
// IconButton and FloatingActionButton, which assign it as their contentItem.
//
// The control gives it the room inside its paddings. The content keeps its own size and
// stands in the middle of that room, as the source's Align does
// (button_style_button.dart:563-572), between whole pixels too. With both, the icon comes
// first and the label after a gap, both centered vertically: the Row of the icon
// constructors (text_button.dart:609-615). In a mirrored layout the icon is on the right.
// With iconAtEnd the label comes first and the icon after the gap, the source's
// IconAlignment.end (button_style_button.dart:61-67), which changes the order of the row's
// children and nothing else (text_button.dart:612-614, filled_button.dart:678-680,
// outlined_button.dart:587-589); in a mirrored layout the icon is then on the left.
//
// A room narrower than the content is given to the label: the Align hands its child the
// width loosely, and the label is Flexible beside the icon (text_button.dart:612,
// filled_button.dart:679, outlined_button.dart:588). The label is then as wide as the
// room beside the icon and the gap, and its text wraps there, as the source's Text with
// its default soft wrap does: at word boundaries, and inside a word that does not fit a
// line by itself. Each line has the fixed line height, and the content's implicit height
// grows with the lines, so the button grows too; its minimum height stays. With an elide
// other than Text.ElideNone the label is one line, cut with an ellipsis where it does not
// fit: the source's TextOverflow.ellipsis cuts the first line that is too wide (flutter
// 3.47.9: painting/text_painter.dart:928-943, rendering/paragraph.dart:377). The implicit
// width is always that of the label on one line, so the room never depends on the lines.
// With overflows there is no room to keep to: the label keeps its width and the content, still
// in the middle, stands out of a room that is narrower, as the source's _ChildOverflowBox has it
// (floating_action_button.dart:934-989).
//
// The colors of the label and of the icon follow a change over 200 ms, linearly: the
// source's Material animates its text style (material.dart:471-473) and the button the
// icon theme (button_style_button.dart:578-582), both over kThemeChangeDuration
// (constants.dart:39). An icon in an IconTheme has its color at once: iconColorFades false
// (button.dart:410-411).
//
// An icon can also stand in the label's place, where the label is no text but an icon: the
// child of a segment without a label (segmented_button.dart:580). It has the icon's size and
// color and is laid out as the label is, after the icon and the gap; it keeps its size in a
// room that is narrower.
//
// The icon keeps its size at every text scale, as the source's Icon does unless it is asked to
// scale (flutter 3.47.9: widgets/icon.dart:267-273, applyTextScaling false); the button gives the gap,
// which shrinks with the text scale (ButtonGeometry.iconSpacing).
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

    // The icon in the label's place, by its name; only without a text
    property string labelIconName

    // Row.spacing between icon and label (text_button.dart:602, 611)
    property real spacing: 0

    property bool mirrored: false

    // The icon after the label: IconAlignment.end (button_style_button.dart:61-67)
    property bool iconAtEnd: false

    // How a label that does not fit its room is cut: Text.ElideNone wraps it into lines,
    // any other value makes it one line with an ellipsis (Text.elide)
    property int elide: Text.ElideNone

    // The content keeps its size in a room that is narrower (see above)
    property bool overflows: false

    // Where the content stands in a room that is wider: in the middle (Qt.AlignHCenter), the
    // source's default, or at the left or the right (Qt.AlignLeft, Qt.AlignRight), as the
    // buttons of a selection's toolbar align it (text_selection_toolbar_text_button.dart:79,
    // desktop_text_selection_toolbar_button.dart:73)
    property int horizontalAlignment: Qt.AlignHCenter

    // Whether the icon's color follows a change over 200 ms, as the label's does
    property bool iconColorFades: true

    // What a button may move of its content, and nothing by itself: the label, or the icon
    // in its place, to the right of where it is laid out, and the icon beside it scaled
    // about its lower left corner and translucent. The segments of a SegmentedButton of
    // Material 3 Expressive do (segmentedbutton/SegmentedButtonSegment.qml).
    property real labelShift: 0
    property real iconScale: 1
    property real iconOpacity: 1
    // How far below the icon's lower edge the corner lies that it is scaled about
    property real iconScaleDrop: 0

    // The parts, for measuring and tests: the lines of the label, or the icon in its place,
    // and the square of the icon; null where there is none
    readonly property Item labelItem: root.hasLabel ? label : root.hasLabelIcon ? labelIcon.item as Item : null
    readonly property Item iconItem: root.hasIcon ? icon : null

    readonly property bool hasLabel: root.text !== ""
    readonly property bool hasLabelIcon: !root.hasLabel && root.labelIconName !== ""
    // An IconButton with an AnimatedIcon says so without a name
    property bool hasIcon: root.iconName !== ""
    // The side of the icon: the start of the row, or its end, as the layout has them
    readonly property bool iconOnRight: root.mirrored !== root.iconAtEnd
    readonly property real gap: (root.hasLabel || root.hasLabelIcon) && root.hasIcon ? root.spacing : 0
    // The label on one line, and the row with it: the implicit width
    readonly property real naturalRowWidth: (root.hasIcon ? root.iconSize : 0) + root.gap + (root.hasLabel ? label.implicitWidth : root.hasLabelIcon ? root.iconSize : 0)
    // The label as it is laid out: its own width, or the room beside the icon and the gap;
    // the icon in its place keeps its size
    readonly property real labelWidth: root.hasLabelIcon ? root.iconSize : !root.hasLabel ? 0 : root.overflows ? label.implicitWidth : Math.min(label.implicitWidth, Math.max(0, root.width - (root.hasIcon ? root.iconSize : 0) - root.gap))
    readonly property real labelHeight: root.hasLabel ? Math.max(1, label.lineCount) * root.lineHeight : root.hasLabelIcon ? root.iconSize : 0
    readonly property real rowWidth: (root.hasIcon ? root.iconSize : 0) + root.gap + root.labelWidth
    readonly property real rowX: root.horizontalAlignment === Qt.AlignLeft ? 0 : root.horizontalAlignment === Qt.AlignRight ? root.width - root.rowWidth : (root.width - root.rowWidth) / 2

    implicitWidth: root.naturalRowWidth
    implicitHeight: Math.max(root.labelHeight, root.hasIcon ? root.iconSize : 0)

    Icon {
        id: icon

        x: root.iconOnRight ? root.rowX + root.rowWidth - root.iconSize : root.rowX
        y: (root.height - root.iconSize) / 2 + (1 - root.iconScale) * root.iconScaleDrop
        visible: root.hasIcon
        scale: root.iconScale
        transformOrigin: Item.BottomLeft
        opacity: root.iconOpacity
        name: root.iconName
        size: root.iconSize
        color: root.iconColor

        Behavior on color {
            enabled: root.iconColorFades

            ColorAnimation {
                duration: 200 // constants.dart:39
            }
        }
    }

    // The icon in the label's place, where the label would be; made only for a content
    // that has one, since every button of the style has a content
    Loader {
        id: labelIcon

        x: (root.iconOnRight ? root.rowX : root.rowX + root.rowWidth - root.iconSize) + root.labelShift
        y: (root.height - root.iconSize) / 2
        active: root.hasLabelIcon

        sourceComponent: Icon {
            name: root.labelIconName
            size: root.iconSize
            color: root.iconColor

            Behavior on color {
                enabled: root.iconColorFades

                ColorAnimation {
                    duration: 200 // constants.dart:39
                }
            }
        }
    }

    // The lines of the label and nothing else: as high as its lines, the glyphs placed by
    // TextLeading, aligned to its own top (controls/Label.qml). Its width is bound to its
    // implicit width, which stays the width of one line, and never the other way round.
    Text {
        id: label

        x: (root.iconOnRight ? root.rowX : root.rowX + root.rowWidth - root.labelWidth) + root.labelShift
        y: (root.height - root.labelHeight) / 2
        width: root.labelWidth
        height: root.labelHeight
        visible: root.hasLabel
        // the control has the name
        Accessible.ignored: true
        text: root.text
        textFormat: Text.PlainText
        // softWrap true and TextAlign.start (flutter 3.47.9: widgets/text.dart:67, 781,
        // 785); one line with an ellipsis (see above)
        wrapMode: root.elide === Text.ElideNone ? Text.Wrap : Text.NoWrap
        elide: root.elide
        maximumLineCount: root.elide === Text.ElideNone ? 2147483647 : 1
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round
        // itself where the text inherits the mirroring.
        horizontalAlignment: root.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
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
