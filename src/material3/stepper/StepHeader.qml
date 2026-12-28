// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The header of a step in a vertical Stepper: the icon between two pieces of the line that joins
// it with its neighbours, and the texts beside it (stepper.dart:790-815, 880-896, referred to as
// S). Not for apps.
StepButton {
    id: control

    // Whether the step before it is active, which colors the line above the icon (S:792)
    required property bool previousActive
    required property bool isFirst
    required property bool isLast

    iconItem: icon
    titleItem: texts.titleItem
    subtitleItem: texts.subtitleItem
    readonly property Item lineAboveItem: control.isFirst ? null : lineAbove
    readonly property Item lineBelowItem: control.isLast ? null : lineBelow

    // The column of the icon with its margin; a thicker line makes it wider (S:797-805)
    readonly property real columnWidth: Math.max(control.stepper.iconWidth + 2 * control.stepper.iconSideMargin, (control.isFirst && control.isLast) ? 0 : control.stepper.connectorThickness)
    readonly property real columnHeight: 16 + 2 * control.stepper.iconVerticalMargin + control.stepper.iconHeight + 16

    implicitWidth: control.leftPadding + control.rightPadding + control.columnWidth + 12 + texts.implicitWidth
    implicitHeight: control.topPadding + control.bottomPadding + Math.max(control.columnHeight, texts.implicitHeight)
    leftPadding: control.stepper.headerHorizontalPadding
    rightPadding: control.stepper.headerHorizontalPadding
    topPadding: control.stepper.headerVerticalPadding
    bottomPadding: control.stepper.headerVerticalPadding

    // InkWell without colors of its own (S:880), as below a ListTile
    background: ListTileSurface {
        control: control
        hovered: control.mouseHovered
    }

    contentItem: Item {
        id: row

        readonly property real columnX: control.mirrored ? row.width - control.columnWidth : 0
        readonly property real columnY: (row.height - control.columnHeight) / 2

        Rectangle {
            id: lineAbove

            x: row.columnX + (control.columnWidth - width) / 2
            y: row.columnY
            width: control.stepper.connectorThickness
            height: 16 // S:497
            visible: !control.isFirst
            // a line of 1 in the middle of a circle of 24 lies half in each of two pixels
            antialiasing: true
            color: control.previousActive ? control.stepper.activeLineColor : control.stepper.inactiveLineColor
        }

        StepIcon {
            id: icon

            x: row.columnX + (control.columnWidth - width) / 2
            y: row.columnY + 16 + control.stepper.iconVerticalMargin
            width: implicitWidth
            height: implicitHeight
            stepper: control.stepper
            look: control.look
            index: control.index
            icon: control.step.icon
        }

        Rectangle {
            id: lineBelow

            x: lineAbove.x
            y: row.columnY + control.columnHeight - 16
            width: control.stepper.connectorThickness
            height: 16
            visible: !control.isLast
            antialiasing: true
            color: control.look.lineColor
        }

        StepTexts {
            id: texts

            x: control.mirrored ? 0 : control.columnWidth + 12 // S:808
            y: (row.height - height) / 2
            width: Math.max(0, row.width - control.columnWidth - 12)
            height: implicitHeight
            look: control.look
            title: control.step.title
            subtitle: control.step.subtitle
            mirrored: control.mirrored
        }
    }
}
