// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// The icon of a step: the circle with its number, a pencil or a check mark, and the triangle of an
// error, of which one is seen, or both while one fades into the other. Not for apps. The
// references S are lines of stepper.dart; the opacities and the colors are StepLook's
// (steplook.h).
Item {
    id: root

    required property StepperFrame stepper
    required property StepLook look
    // From 0 on
    required property int index
    // The step's own icon, in the place of what the state shows
    property Item icon: null

    // The parts, for measuring and tests: the circle, the triangle, null until there is one, and
    // what is seen in them, a Text, an Icon or the own icon
    readonly property Rectangle circleItem: circle
    readonly property Item triangleItem: triangleLoader.item as Item
    readonly property Item markItem: {
        if (root.icon !== null)
            return root.icon;
        const mark = root.look.triangleOnTop ? (root.triangleItem as TriangleIcon)?.mark : circleMark;
        return (mark as Mark)?.shownItem ?? null;
    }

    // What the state shows (S:511-516)
    component Mark: Item {
        id: mark

        property int shownState: Step.Indexed
        property color color: "#ffffff"

        readonly property bool isText: mark.shownState !== Step.Editing && mark.shownState !== Step.Complete
        readonly property Item shownItem: mark.isText ? text : glyph

        implicitWidth: mark.shownItem.implicitWidth
        implicitHeight: mark.shownItem.implicitHeight

        // _kStepStyle, 12 on top of the default text style, bodyMedium (S:117, 512, 515; flutter:
        // widgets/text.dart:720). The error mark is white in every theme.
        Label {
            id: text

            readonly property textStyle textStyle: mark.Theme.textTheme.bodyMedium.copyWith(12)

            Accessible.ignored: true
            visible: mark.isText
            text: mark.shownState === Step.Error ? "!" : root.index + 1
            font: text.textStyle.font
            color: mark.shownState === Step.Error ? "#ffffff" : mark.color
        }

        Icon {
            id: glyph

            visible: !mark.isText
            name: mark.isText ? "" : mark.shownState === Step.Editing ? "edit" : "check"
            size: 18 // S:513-514
            color: mark.color
        }
    }

    // _TrianglePainter (S:1025-1047) in the middle of the icon's box (S:572-575)
    component TriangleIcon: Item {
        id: triangle

        readonly property Mark mark: triangleMark
        readonly property Item slot: triangleSlot

        implicitWidth: root.stepper.iconWidth
        implicitHeight: root.stepper.iconHeight * 0.866025 // _kTriangleSqrt (S:125)

        Shape {
            anchors.fill: parent
            // smooth edges, as those of the source's Paint
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                fillColor: root.look.triangleColor
                strokeColor: "transparent"
                strokeWidth: -1
                startX: 0
                startY: triangle.height

                PathLine {
                    x: triangle.width
                    y: triangle.height
                }

                PathLine {
                    x: triangle.width / 2
                    y: 0
                }
            }
        }

        // The exclamation mark in the middle, since it is in a Center that takes all of the
        // Align's room (S:515); anything else at Alignment(0.0, 0.8) (S:579)
        Mark {
            id: triangleMark

            x: (triangle.width - triangleMark.width) / 2
            y: (triangle.height - triangleMark.height) * (triangleMark.shownState === Step.Error ? 0.5 : 0.9)
            visible: root.icon === null
            shownState: root.look.triangleState
            color: root.look.markColor
        }

        Item {
            id: triangleSlot

            x: (triangle.width - (root.icon?.width ?? 0)) / 2
            y: (triangle.height - (root.icon?.height ?? 0)) * 0.9
        }
    }

    // The own icon is one item: it is in the shape that comes or stays
    readonly property Item iconSlot: root.look.triangleOnTop ? (root.triangleItem as TriangleIcon)?.slot ?? circleSlot : circleSlot
    property Item placedIcon: null

    function placeIcon(): void {
        if (root.placedIcon !== null && root.placedIcon !== root.icon && (root.placedIcon.parent === circleSlot || root.placedIcon.parent === root.iconSlot))
            root.placedIcon.parent = null;
        root.placedIcon = root.icon;
        if (root.icon !== null)
            root.icon.parent = root.iconSlot;
    }

    onIconChanged: root.placeIcon()
    onIconSlotChanged: root.placeIcon()
    Component.onCompleted: root.placeIcon()

    implicitWidth: root.stepper.iconWidth
    implicitHeight: root.stepper.iconHeight

    Item {
        id: circleHolder

        anchors.fill: parent
        opacity: root.look.circleOpacity
        visible: circleHolder.opacity > 0
        // the circle and what is in it fade as one
        layer.enabled: circleHolder.opacity > 0 && circleHolder.opacity < 1

        // BoxShape.circle: as large as the shorter side allows, in the middle (S:545)
        Rectangle {
            id: circle

            x: (parent.width - circle.width) / 2
            y: (parent.height - circle.height) / 2
            width: Math.min(root.stepper.iconWidth, root.stepper.iconHeight)
            height: circle.width
            radius: circle.width / 2
            antialiasing: true
            color: root.look.circleColor
        }

        Mark {
            id: circleMark

            x: (parent.width - circleMark.width) / 2
            y: (parent.height - circleMark.height) / 2
            visible: root.icon === null
            shownState: root.look.circleState
            color: root.look.markColor
        }

        Item {
            id: circleSlot

            x: (parent.width - (root.icon?.width ?? 0)) / 2
            y: (parent.height - (root.icon?.height ?? 0)) / 2
        }
    }

    // Most steppers never have one
    Loader {
        id: triangleLoader

        readonly property bool needed: root.look.triangleOnTop || root.look.triangleOpacity > 0

        anchors.centerIn: parent
        anchors.alignWhenCentered: false
        z: root.look.triangleOnTop ? 1 : -1
        active: triangleLoader.needed
        opacity: root.look.triangleOpacity
        visible: triangleLoader.opacity > 0
        layer.enabled: triangleLoader.opacity > 0 && triangleLoader.opacity < 1

        sourceComponent: TriangleIcon {}
    }
}
