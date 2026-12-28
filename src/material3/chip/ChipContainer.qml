// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the Material, the Ink and the InkWell its RawChip
// builds a chip of (chip.dart, material.dart, ink_well.dart), in the colors of its ThemeData
// (theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The container of a chip: its surface, its fill, its side, the shadow of its press and what
// shows that it is hovered, focused or pressed. Not for apps: a helper of RawChip, which assigns
// it as its background and gives it the colors of its state. The references C, M and TD below are
// chip.dart, material.dart and theme_data.dart.
//
// What the source paints, from the bottom to the top:
// - The shadow of the Material's elevation in its shadow color (C:1386-1387; M:913-920),
//   both of which the chip gives (ChipDefaults.qml). A change of either takes 75 ms along
//   fastOutSlowIn (C:980, 1389; M:544-545, 877-887): animatedElevation and
//   animatedShadowColor. Most chips never have a shadow, so the ElevationShadow is made when
//   there is one to see, an elevation on its way together with a shadow color on its way,
//   and stays, as a button's (buttons/ButtonContainer.qml).
// - The chip's Material (C:1385-1391) has no color of its own, so it is filled in the
//   theme's canvasColor, the color scheme's surface (M:452-455, TD:548): a flat chip that is
//   not selected is not transparent. That is the item's color.
// - An Ink on it (C:1413-1417) paints the fill of the chip's state, fillColor, and then the
//   shape's side in sideColor, both at once when the state changes.
// - The highlights and the splash of the chip's InkWell (C:1392-1409), which is given no
//   color: they have the colors of the theme and not the state layer opacities of Material 3
//   (ink_well.dart:1073-1078, 1133-1135), as a list tile's (listtile/ListTileBackground.qml):
//   hovered black, or white in a dark theme, at 0.04, focused at 0.12 (TD:563-564), the
//   pressed highlight #bcbcbc at 0x66 of 0xff and the splash #c8c8c8 at 0x66, in a dark theme
//   both #cccccc at 0x40 (TD:597-598). So there are two state layers, as there (ChipInk);
//   they are made with the first hover, focus or press and stay. The hovered state is the
//   container's hovered, which the chip gives from its HoverSensor.
// - The highlights and the splash of the delete button of a chip that can be deleted, an
//   InkWell of its own on the same Material (C:1291-1297): ChipDeleteInk, made with the
//   first hover, focus or press of deleteButton.
// - The chip's content, which is not in this item.
// - The side again: the Material paints its shape's side over all it holds
//   (borderOnForeground, M:203, 943-949), and changes to another one over 75 ms along
//   fastOutSlowIn (C:980, 1389; M:544). That is animatedSideColor. A translucent side is so
//   drawn twice, and a side that goes is still seen for a moment over a chip that has its
//   new fill already.
//
// The shape is a rounded rectangle of 8 (generated/filter_chip_defaults_m3.g.dart:13). Its
// side is the ring between it and the rounded rectangle 1 further in, whose corners are 1
// less round (flutter: painting/rounded_rectangle_border.dart:124-136), which is the border
// of a Rectangle; it is a Rectangle of its own because a Rectangle does not draw its border
// over its own fill, as in checkbox/CheckBoxIndicator.qml.
//
// Known deviation from the source: the Material moves its elevation, its shadow color and its
// side on one clock, so a change of one of them begins the way of the others anew from where
// they are (M:877-900; flutter: widgets/implicit_animations.dart:393-404); here each goes its own
// way, as in buttons/ButtonContainer.qml. They differ only when one changes while another is
// on its way and does not change with it, as when an app selects a chip during a press.
Rectangle {
    id: root

    required property T.AbstractButton control

    // Whether a mouse hovers the chip: the hovered of the chip's HoverSensor, never the
    // control's own hovered, which a touch makes true as well
    property bool hovered: false
    // Whether the chip takes a tap: the InkWell of one that does not shows nothing, also not the
    // focus of its delete button (ink_well.dart:1180-1191)
    property bool interactive: true
    // Whether the control is pressed by the keyboard and not by a pointer
    property bool keyPress: false

    // The fill of the chip's state; transparent for none
    property color fillColor: "#00000000"
    // BorderSide.color of the shape's side; transparent for none
    property color sideColor: "#00000000"
    // BorderSide.width (flutter: painting/borders.dart:71)
    readonly property real sideWidth: 1

    // The Material's elevation and shadowColor (C:1386-1387)
    property real elevation: 0
    property color shadowColor: "#00000000"

    // The side the Material paints: sideColor on its way
    property color animatedSideColor: root.sideColor
    // What the shadow shows: the two values on their way
    property real animatedElevation: root.elevation
    property color animatedShadowColor: root.shadowColor

    // The delete button of a chip that can be deleted, null while there is none, and the box
    // of its icon in the container
    property ChipDeleteButton deleteButton: null
    property rect deleteIconRect: Qt.rect(0, 0, 0, 0)

    // The parts, for tests: the side over the ink, and the shadow and the ink of the chip and
    // of its delete button, null until they were needed
    readonly property Item foregroundSideItem: foregroundSide
    property ElevationShadow shadow: null
    property ChipInk ink: null
    property ChipDeleteInk deleteInk: null

    // Whether the chip shows the focus of the keyboard, its own or its delete button's
    // (ChipInk.qml): only when it takes a tap, also when an app gave a Chip the focus
    readonly property bool focused: root.interactive && (root.control.visualFocus || (root.deleteButton?.visualFocus ?? false))
    readonly property bool needsShadow: (root.elevation > 0 || root.animatedElevation > 0) && (root.shadowColor.a > 0 || root.animatedShadowColor.a > 0)
    readonly property bool needsInk: root.hovered || root.focused || root.control.down
    readonly property bool needsDeleteInk: root.deleteButton !== null && (root.deleteButton.mouseOver || root.deleteButton.visualFocus || root.deleteButton.inkDown)

    function makeNeeded(): void {
        if (root.needsShadow && root.shadow === null)
            root.shadow = shadowComponent.createObject(root) as ElevationShadow;
        if (root.needsInk && root.ink === null)
            root.ink = inkComponent.createObject(root, {
                container: root
            }) as ChipInk;
        if (root.needsDeleteInk && root.deleteInk === null)
            root.deleteInk = deleteInkComponent.createObject(root, {
                container: root
            }) as ChipDeleteInk;
    }

    // The ink of a delete button goes with it
    function dropDeleteInk(): void {
        const ink = root.deleteInk;
        if (ink === null)
            return;
        root.deleteInk = null;
        ink.destroy();
    }

    // RoundedRectangleBorder of 8 (generated/filter_chip_defaults_m3.g.dart:13)
    radius: 8
    // canvasColor (M:452-455, TD:548)
    color: root.Theme.colorScheme.surface

    onNeedsShadowChanged: root.makeNeeded()
    onNeedsInkChanged: root.makeNeeded()
    onNeedsDeleteInkChanged: root.makeNeeded()
    onDeleteButtonChanged: {
        root.dropDeleteInk();
        root.makeNeeded();
    }
    Component.onCompleted: root.makeNeeded()

    Behavior on animatedSideColor {
        ColorAnimation {
            duration: 75 // pressedAnimationDuration (C:980, 1389)
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Easings.legacy // Curves.fastOutSlowIn (M:544)
        }
    }

    Behavior on animatedElevation {
        NumberAnimation {
            duration: 75 // pressedAnimationDuration (C:980, 1389)
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Easings.legacy // Curves.fastOutSlowIn (M:544)
        }
    }

    Behavior on animatedShadowColor {
        ColorAnimation {
            duration: 75 // pressedAnimationDuration (C:980, 1389)
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Easings.legacy // Curves.fastOutSlowIn (M:544)
        }
    }

    // The Ink's decoration (C:1413-1417): the fill
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: root.fillColor
        visible: root.fillColor.a > 0
    }

    // and the side, at once
    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: "#00000000"
        border.width: root.sideWidth
        border.color: root.sideColor
        border.pixelAligned: false
        visible: root.sideColor.a > 0
    }

    // The Material's side, over the ink (M:943-949)
    Rectangle {
        id: foregroundSide

        anchors.fill: parent
        z: 2
        radius: root.radius
        color: "#00000000"
        border.width: root.sideWidth
        border.color: root.animatedSideColor
        border.pixelAligned: false
        visible: root.animatedSideColor.a > 0
    }

    Component {
        id: shadowComponent

        ElevationShadow {
            anchors.fill: parent
            // behind the surface
            z: -1
            radius: root.radius
            elevation: root.animatedElevation
            color: root.animatedShadowColor
        }
    }

    Component {
        id: inkComponent

        ChipInk {
            anchors.fill: parent
            // over the fill and the first side, below the Material's side
            z: 1
        }
    }

    Component {
        id: deleteInkComponent

        ChipDeleteInk {
            anchors.fill: parent
            // as the chip's ink
            z: 1
        }
    }
}
