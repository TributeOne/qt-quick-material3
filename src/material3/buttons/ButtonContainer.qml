// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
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
// layer. Not for apps: a helper of TextButton, FilledButton, OutlinedButton, ElevatedButton,
// IconButton and FloatingActionButton, which assign it as their background and give it the
// colors of their state.
//
// It is the source's Material (button_style_button.dart:628-641) with the InkWell on it
// (:583-600):
// - The fill is the item's color. It changes at once (material.dart:550). That of an
//   ElevatedButton that is disabled waits until the shadow is gone (ElevatedButton.qml).
// - The shape is a stadium (text_button_defaults_m3.g.dart:103), but for a
//   FloatingActionButton, whose radius is 16 (fab_defaults_m3.g.dart:55-57). The
//   corner radii of Rectangle (topLeftRadius, ...) reach the outline, the shadow and the
//   state layer too: a segment of a SegmentedButton is a TextButton whose fill and ink the
//   source clips to the rounded ends of the whole button (segmented_button.dart:1090-1108).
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
// - A label button or an IconButton of Material 3 Expressive has another shape while it is
//   pressed and while it is selected. It gives the shape of its state (expressiveShape) while it has that
//   form: the container then goes there over 200 ms as the source's Material does
//   (material.dart:870-927; buttonshapemotion.h), from the shape it shows, the outline and
//   the shadow with it, while the state layers have the new shape at once, as the InkWell
//   has it (button_style_button.dart:596). What moves the shape (shapeMotion) is made with the
//   first change that moves, and stays until the level changes. Shown at once, without a way: the shape a button is
//   made with, and the shape of another level, as the sizes and the fill of a level are (the
//   color of the outline and the elevation go to those of another level over their 200 ms,
//   as they go to those of another state, and as the source's Material lets them); a button
//   that is made without a parent and given one later comes to the level of its theme only
//   then.
// - The shape is the container's own to show only while nobody else has set it: a radius
//   that differs from the one the container showed last, or a single corner with a radius
//   of its own, is the app's (or that of a control which sets them where it declares its
//   container), and stays. Nothing moves the shape of such a button, and its state layers
//   have its corners. Who gives them back resets the four corners and calls retakeShape().
// - A FilledButton, an OutlinedButton or an ElevatedButton of Material 3 Expressive that is
//   checkable is a toggle button (toggles). What tells assistive technology so
//   (ButtonToggle) is made when such a button is first checkable; with Theme.Material3 a
//   checkable button is what Qt Quick Controls makes of it. An IconButton tells of its
//   selection by itself, in both levels, and does not set toggles.
// - The control gives the container no id: a delegate with an id is made also where an app
//   replaces it (Qt Quick Controls defers a delegate only while nothing names it), so the
//   container watches by itself what it has to follow.
//
// Known deviations from the source: when an opaque fill becomes translucent while the
// elevation falls to 0, the source changes the fill only after the elevation
// (button_style_button.dart:535-560); here only an ElevatedButton does, and the fill of a
// FilledButton, which has an elevation under a mouse only, changes at once. A
// FloatingActionButton keeps the elevation it has at rest when it is disabled, which never
// falls to 0, so the source has nothing to put off there. A missing outline fades to
// transparent at its width, where the source also lets the width shrink. The source moves the
// shape, the elevation and the side in one tween, which begins anew when any of them changes
// (flutter: widgets/implicit_animations.dart:394-405); here each has its own way, of the same
// duration and curve, and a change of one leaves the others on theirs. A change of the level
// while the button is there shows the shape of the new level at once, where the source's
// Material goes there over 200 ms.
Rectangle {
    id: root

    required property T.AbstractButton control

    // BorderSide.color of ButtonStyle.side; transparent for no side
    property color outlineColor: "#00000000"
    // BorderSide.width; 1 unless a side says otherwise (flutter: painting/borders.dart:71)
    property real outlineWidth: 1

    // ButtonStyle.shape of the Expressive defaults for the state of a button that has its
    // Material 3 Expressive form: the corner radius of a rounded rectangle, Shapes.full for a
    // stadium. Negative, the default: the button has not that form. The level and the shape
    // are one value so that they never change one after the other in one moment.
    property real expressiveShape: -1
    // Whether the button has its Material 3 Expressive form, and ButtonStyle.shape for its
    // state and level, which the container follows (see above): expressiveShape, and a
    // stadium with Theme.Material3. Both follow from expressiveShape and are written when
    // that changes.
    property bool expressive: false
    property real shape: Shapes.full
    // Whether the control is a toggle button while it is expressive and checkable (see
    // above)
    property bool toggles: false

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
    // What moves the shape; null until the shape first changes
    property ButtonShapeMotion shapeMotion: null
    // What tells of a toggle button; null until the button is first one
    property ButtonToggle toggle: null
    // Whether the container is made: what changes after that moves
    property bool completed: false
    // The radius the container showed last by itself; another one is somebody else's
    property real shownRadius: Shapes.full

    readonly property bool needsOutline: root.outlineColor.a > 0 || root.animatedOutlineColor.a > 0
    readonly property bool needsShadow: root.elevation > 0 || root.animatedElevation > 0
    readonly property bool needsInk: root.hovered || root.control.visualFocus || root.control.down
    readonly property bool needsToggle: root.toggles && root.expressive && root.control.checkable

    function makeNeeded(): void {
        if (root.needsShadow && root.shadow === null)
            root.shadow = shadowComponent.createObject(root) as ElevationShadow;
        if (root.needsOutline && root.outline === null)
            root.outline = outlineComponent.createObject(root) as Outline;
        if (root.needsInk && root.ink === null)
            root.ink = inkComponent.createObject(root, {
                container: root
            }) as ButtonInk;
        if (root.needsToggle && root.toggle === null)
            root.toggle = ButtonParts.toggle.createObject(root, {
                container: root
            }) as ButtonToggle;
    }

    // Whether the corners are the container's own to show (see above). A function, so that
    // a button whose shape never changes does not watch its corners.
    function ownsShape(): bool {
        return root.radius === root.shownRadius && root.topLeftRadius === root.radius && root.topRightRadius === root.radius && root.bottomLeftRadius === root.radius && root.bottomRightRadius === root.radius;
    }

    // Draws a radius of the shape, unless the corners are somebody else's
    function show(radius: real): void {
        if (!root.ownsShape())
            return;
        root.shownRadius = radius;
        root.radius = radius;
    }

    // Takes the shape of the state and the level and shows it: at once while the container
    // is made and for another level, on the way there for another state
    function followShape(atOnce: bool): void {
        const shape = root.expressive ? root.expressiveShape : Shapes.full;
        if (shape === root.shape)
            return;
        root.shape = shape;
        if (!root.ownsShape())
            return;
        if (atOnce || !root.completed) {
            if (root.shapeMotion !== null) {
                root.shapeMotion.destroy();
                root.shapeMotion = null;
            }
            root.show(shape);
            return;
        }
        if (root.shapeMotion === null)
            root.shapeMotion = ButtonParts.shapeMotion.createObject(root, {
                container: root,
                shape: root.radius
            }) as ButtonShapeMotion;
        root.shapeMotion.shape = shape;
    }

    // The corners are the container's own again, after somebody else had set them (a
    // connected MaterialButtonGroup): it shows the shape of its state at
    // once, and what moved its shape before is gone, since it knows an older shape
    function retakeShape(): void {
        if (root.shapeMotion !== null) {
            root.shapeMotion.destroy();
            root.shapeMotion = null;
        }
        root.show(root.shape);
    }

    onNeedsOutlineChanged: root.makeNeeded()
    onNeedsShadowChanged: root.makeNeeded()
    onNeedsInkChanged: root.makeNeeded()
    onNeedsToggleChanged: root.makeNeeded()
    onExpressiveShapeChanged: {
        const expressive = root.expressiveShape >= 0;
        const anotherLevel = expressive !== root.expressive;
        root.expressive = expressive;
        root.followShape(anotherLevel);
    }
    Component.onCompleted: {
        root.completed = true;
        root.makeNeeded();
    }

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
            strokeWidth: root.outlineWidth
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
