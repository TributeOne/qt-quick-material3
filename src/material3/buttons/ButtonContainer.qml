// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the Material and the InkWell its ButtonStyleButton
// (button_style_button.dart) builds a button of.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The container of a button of the style: its fill, its outline, its shadow and its state
// layer. Not for apps: a helper of TextButton, FilledButton, OutlinedButton, IconButton and
// FloatingActionButton, which assign it as their background and give it the colors of their
// state.
//
// It is the source's Material (button_style_button.dart:628-641) with the InkWell on it
// (:583-600):
// - The fill is the item's color. It changes at once (material.dart:550).
// - The shape is a stadium (text_button_defaults_m3.g.dart:103), but for a
//   FloatingActionButton, whose radius is 16 (fab_defaults_m3.g.dart:55-57). The
//   corner radii of Rectangle (topLeftRadius, ...) reach the outline, the shadow and the
//   state layer too: a segment of a SegmentedButton is a TextButton whose fill and ink the
//   source clips to the rounded ends of the whole button (segmented_button.dart:1085-1103).
// - The outline is the shape's side, drawn inside the edge, over the fill and below the
//   state layer (borderOnForeground: false, button_style_button.dart:638), one logical pixel
//   wide (flutter: painting/borders.dart:71, 73). It is an Outline, which strokes the
//   stadium as the source's StadiumBorder.paint does through Skia (flutter:
//   painting/stadium_border.dart:116). No outline is a transparent outlineColor.
// - The shadow is that of the elevation, which is animated like the outline over 200 ms
//   with the curve fastOutSlowIn (material.dart:544-545, constants.dart:39,
//   flutter: animation/curves.dart:1867).
// - The state layer is in overlayColor at the three opacities. Its hovered is the
//   container's hovered, which the button gives from its HoverSensor: the hover of a
//   mouse, never that of a finger, which the control's own hovered also counts
//   (ink_well.dart:1379-1390). The press may have a color of its own,
//   pressedOverlayColor, which one of the buttons needs
//   (outlined_icon_button_defaults_m3.g.dart:65-73); it is then a second layer over the
//   first, since a StateLayer has one color. The ripple of such a press may have yet
//   another one, rippleColor, as a FloatingActionButton's has.
// - Most buttons have no outline or no shadow, and are never hovered, focused or pressed. So
//   the outline, the shadow and the state layers (ButtonInk) are made when there is something
//   of them to see, and stay. The elevation and the outline's color are on their way as if
//   they had been there.
//
// Known deviations from the source: when an opaque fill becomes translucent while the
// elevation falls to 0, the source changes the fill only after the elevation
// (button_style_button.dart:535-560); here it changes at once. A missing outline fades
// to transparent at its width, where the source also lets the width shrink.
Rectangle {
    id: root

    required property T.AbstractButton control

    // BorderSide.color of ButtonStyle.side; transparent for no side
    property color outlineColor: "#00000000"

    // Whether a mouse hovers the button: the hovered of the button's HoverSensor, never
    // the control's own hovered, which a touch makes true as well
    property bool hovered: false

    // ButtonStyle.overlayColor: the color, and the opacity per state
    property color overlayColor: "#00000000"
    property color pressedOverlayColor: root.overlayColor
    // The ripple of a press that has a color of its own; its alpha counts, as in StateLayer
    property color rippleColor: root.pressedOverlayColor
    property real hoverOpacity: StateLayers.hoverOpacity
    property real focusOpacity: StateLayers.focusOpacity
    property real pressedOpacity: StateLayers.pressedOpacity

    // The box of the source's InkWell, in the container's coordinates, where it is larger
    // than the container: the ripple grows in it (StateLayer.rippleRect). Empty is the
    // container.
    property rect rippleRect: Qt.rect(0, 0, 0, 0)

    // ButtonStyle.elevation and ButtonStyle.shadowColor
    property real elevation: 0
    property color shadowColor: "#00000000"

    // What is shown: the two values on their way
    property color animatedOutlineColor: root.outlineColor
    property real animatedElevation: root.elevation

    readonly property bool pressHasOwnColor: !Qt.colorEqual(root.pressedOverlayColor, root.overlayColor)

    // The outline as it is drawn; null until there is one to see
    property Outline outline: null
    property ElevationShadow shadow: null
    property ButtonInk ink: null

    readonly property bool needsOutline: root.outlineColor.a > 0 || root.animatedOutlineColor.a > 0
    readonly property bool needsShadow: root.elevation > 0 || root.animatedElevation > 0
    readonly property bool needsInk: root.hovered || root.control.visualFocus || root.control.down

    function makeNeeded(): void {
        if (root.needsShadow && root.shadow === null)
            root.shadow = shadowComponent.createObject(root) as ElevationShadow;
        if (root.needsOutline && root.outline === null)
            root.outline = outlineComponent.createObject(root) as Outline;
        if (root.needsInk && root.ink === null)
            root.ink = inkComponent.createObject(root, {
                container: root
            }) as ButtonInk;
    }

    onNeedsOutlineChanged: root.makeNeeded()
    onNeedsShadowChanged: root.makeNeeded()
    onNeedsInkChanged: root.makeNeeded()
    Component.onCompleted: root.makeNeeded()

    // StadiumBorder (text_button_defaults_m3.g.dart:103)
    radius: Shapes.full

    Behavior on animatedOutlineColor {
        ColorAnimation {
            duration: 200 // constants.dart:39
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Easings.legacy // material.dart:544
        }
    }

    Behavior on animatedElevation {
        NumberAnimation {
            duration: 200 // constants.dart:39
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Easings.legacy // material.dart:544
        }
    }

    Component {
        id: shadowComponent

        ElevationShadow {
            anchors.fill: parent
            z: -1
            topLeftRadius: root.topLeftRadius
            topRightRadius: root.topRightRadius
            bottomLeftRadius: root.bottomLeftRadius
            bottomRightRadius: root.bottomRightRadius
            elevation: root.animatedElevation
            color: root.shadowColor
        }
    }

    Component {
        id: outlineComponent

        Outline {
            anchors.fill: parent
            topLeftRadius: root.topLeftRadius
            topRightRadius: root.topRightRadius
            bottomLeftRadius: root.bottomLeftRadius
            bottomRightRadius: root.bottomRightRadius
            strokeWidth: 1 // flutter: painting/borders.dart:71
            color: root.animatedOutlineColor
        }
    }

    Component {
        id: inkComponent

        ButtonInk {
            anchors.fill: parent
            // over the outline, whichever was made first
            z: 1
        }
    }
}
