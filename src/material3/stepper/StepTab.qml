// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A step in the header of a horizontal Stepper: the icon, the label below it, and the texts beside
// them (stepper.dart:911-938, referred to as S). Not for apps. Its ink is not in it but on the
// surface of the header (StepTabInk.qml).
StepButton {
    id: control

    // The step's label (S:927)
    label: control.step.label
    // Whether any step has a label (S:478-480)
    required property bool anyLabel
    // The height that the header has for its steps; below 0: as high as they are (S:977)
    required property real rowHeight

    iconItem: icon
    titleItem: texts.titleItem
    subtitleItem: texts.subtitleItem
    labelItem: labelText.visible ? labelText : null

    readonly property bool hasLabel: control.label !== ""
    // Padding around the texts: 12 at the start, or the margin of the icon on every side (S:933)
    readonly property real marginStart: control.stepper.stepIconMargin >= 0 ? control.stepper.stepIconMargin : 12
    readonly property real marginElse: control.stepper.iconSideMargin
    readonly property real iconBoxWidth: control.stepper.iconWidth + 2 * control.stepper.iconSideMargin
    readonly property real iconBoxHeight: control.stepper.iconHeight + 2 * control.stepper.iconVerticalMargin
    readonly property real columnWidth: Math.max(control.iconBoxWidth, control.hasLabel ? labelText.implicitWidth : 0)
    // 24 above the icon and 24 for the label (S:925-928)
    readonly property real columnHeight: control.iconBoxHeight + (control.hasLabel ? 48 : 0)
    readonly property real boxHeight: control.rowHeight >= 0 ? Math.min(control.anyLabel ? 104 : 72, control.rowHeight) : control.anyLabel ? 104 : 72 // S:921

    implicitWidth: control.columnWidth + control.marginStart + texts.implicitWidth + control.marginElse
    implicitHeight: Math.max(control.boxHeight, texts.implicitHeight + 2 * control.marginElse)

    contentItem: Item {
        id: row

        readonly property real columnX: control.mirrored ? row.width - control.columnWidth : 0
        // MainAxisAlignment.center, and from the top on where the column is higher than its box
        readonly property real columnY: (row.height - control.boxHeight) / 2 + Math.max(0, (control.boxHeight - control.columnHeight) / 2)

        StepIcon {
            id: icon

            x: row.columnX + (control.columnWidth - width) / 2
            y: row.columnY + (control.hasLabel ? 24 : 0) + control.stepper.iconVerticalMargin
            width: implicitWidth
            height: implicitHeight
            stepper: control.stepper
            look: control.look
            index: control.index
            icon: control.step.icon
        }

        Label {
            id: labelText

            Accessible.ignored: true
            x: row.columnX + (control.columnWidth - width) / 2
            y: row.columnY + 24 + control.iconBoxHeight
            visible: control.hasLabel
            text: control.label
            textFormat: Text.PlainText
            font: control.Theme.textTheme.bodyLarge.font // S:746
            lineHeight: control.Theme.textTheme.bodyLarge.pixelLineHeight
            color: control.look.labelColor
        }

        StepTexts {
            id: texts

            x: control.mirrored ? control.marginElse : control.columnWidth + control.marginStart
            y: (row.height - height) / 2
            width: implicitWidth
            height: implicitHeight
            look: control.look
            title: control.step.title
            subtitle: control.step.subtitle
            mirrored: control.mirrored
        }
    }
}
