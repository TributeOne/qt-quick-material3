// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): what its Checkbox paints (checkbox.dart, the
// painter _CheckboxPainter) with the defaults of Material 3
// (generated/checkbox_defaults_m3.g.dart), and the animations of the framework's
// ToggleableStateMixin and ToggleablePainter (Flutter 3.47.9,
// https://github.com/flutter/flutter: widgets/toggleable.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: CB is checkbox.dart, CBD generated/checkbox_defaults_m3.g.dart, TG
// flutter: widgets/toggleable.dart.

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// The picture of a check box: the radial reaction, the box with its side and the check
// mark or the dash, in the box the source's Checkbox has. The indicator of CheckBox and of
// CheckboxListTile, not an interface for apps.
//
// The item is the source's Checkbox: 48 by 48 where padded is true
// (MaterialTapTargetSize.padded), 40 by 40 where it is false (shrinkWrap) (CB:549-559); the
// density of the defaults is always the standard one, which adds nothing (CBD:130). The
// painted box of 18 lies in its middle (CB:438, 873). A disabled check box is the item's
// effective enabled (that of CheckBox or CheckboxListTile it belongs to).
//
// The source animates a change of the value in 200 ms (TG:21, 152-161): the fill comes in
// over the first quarter, the side gives way to the fill over the first half while the
// box shrinks by one pixel on each side, and the check mark is drawn over the second half
// while the box grows back (CB:761-776, 868-919). The reaction is a circle around the
// middle of the item, below the box (CB:870, TG:620-647): it grows to the splash radius
// in 100 ms on a press (TG:106, 162-163, 228-235) and shrinks on the release; while the
// check box is hovered or focused it has the splash radius at once and fades in within
// 50 ms (TG:24, 164-181, 640-642).
//
// The parts, for measuring and tests (read-only): boxItem is the box as it is drawn at the
// moment (18 by 18 when settled), sideItem the ring of the side inside it, checkItem the
// shape that draws the check mark or the dash, reactionItem the circle of the reaction.
Item {
    id: root

    // The source's value: Qt.Unchecked (false), Qt.Checked (true), Qt.PartiallyChecked
    // (null, only for a tristate check box)
    property int checkState: Qt.Unchecked
    // The source's isError
    property bool isError: false
    // MaterialTapTargetSize.padded: 48 instead of 40
    property bool padded: false
    // The states of the reaction: a mouse over the item, the focus from the keyboard, a
    // press that is down (the source's downPosition, TG:225-235)
    property bool hovered: false
    property bool focused: false
    property bool pressed: false

    readonly property Item boxItem: box
    readonly property Item sideItem: side
    readonly property Item checkItem: mark
    readonly property Item reactionItem: reaction

    // The value before the last change, which the painter draws from (CB:448-463)
    readonly property int previousCheckState: internal.previousCheckState
    // position.value of the source (TG:56-57, 157-161): the controller's value along easeIn,
    // or easeOut while the controller runs back, in [0, 1]. It is the t the painter draws
    // with in every case (CB:874-919).
    readonly property real position: internal.positionCurveReverse ? internal.easeOut.valueForProgress(positionController.value) : internal.easeIn.valueForProgress(positionController.value)

    // The square of the box: 18 (CB:438, 686), in the middle of the item (CB:873)
    readonly property real edgeSize: 18
    // _kStrokeWidth (CB:687)
    readonly property real strokeWidth: 2
    readonly property real originX: root.width / 2 - root.edgeSize / 2
    readonly property real originY: root.height / 2 - root.edgeSize / 2

    // WidgetState.selected: value ?? true (TG:301)
    readonly property bool selected: root.checkState !== Qt.Unchecked

    // The colors of the fill (CBD:47-62), resolved for the selected and the unselected
    // states as the painter's activeColor and inactiveColor (CB:568-585)
    readonly property color activeColor: {
        const colors = root.Theme.colorScheme;
        if (!root.enabled)
            return root.withOpacity(colors.onSurface, 0.38); // CBD:51
        if (root.isError)
            return colors.error; // CBD:57
        return colors.primary; // CBD:59
    }
    // CBD:53, 61
    readonly property color inactiveColor: "#00000000"

    // The side (CBD:19-44) for the selected and the unselected states (CB:587-594). The
    // states of a check box hold no pressed (TG:297-302), so the side of a press is that of
    // the hover or the focus that comes with it, if any.
    readonly property real activeSideWidth: root.enabled ? 0 : 2 // CBD:28, 23
    readonly property color activeSideColor: "#00000000" // CBD:23, 28
    readonly property real inactiveSideWidth: 2 // CBD:25-42
    readonly property color inactiveSideColor: {
        const colors = root.Theme.colorScheme;
        if (!root.enabled)
            return root.withOpacity(colors.onSurface, 0.38); // CBD:25
        if (root.isError)
            return colors.error; // CBD:31
        if (root.hovered || root.focused)
            return colors.onSurface; // CBD:36-40
        return colors.onSurfaceVariant; // CBD:42
    }

    // The color of the check mark and the dash, resolved for the states of the value now
    // (CBD:66-82, CB:639-643): transparent while unchecked, so that the mark of a check box
    // that is being unchecked is gone at once
    readonly property color checkColor: {
        const colors = root.Theme.colorScheme;
        if (!root.enabled)
            return root.selected ? colors.surface : "#00000000"; // CBD:70, 72
        if (root.selected)
            return root.isError ? colors.onError : colors.onPrimary; // CBD:76, 78
        return "#00000000"; // CBD:80
    }

    // The colors of the reaction (CB:596-637): the overlay color (CBD:85-121) for the
    // states with the focus, with the hover, and with a press, the last for the selected
    // and the unselected states. While a press is down, the hover and the focus have the
    // press's color (CB:630-637).
    readonly property color activePressedColor: root.overlayColor(true, false, false, true)
    readonly property color inactivePressedColor: root.overlayColor(false, false, false, true)
    readonly property color pressedColor: root.selected ? root.activePressedColor : root.inactivePressedColor
    readonly property color hoverColor: root.pressed ? root.pressedColor : root.overlayColor(root.selected, true, root.focused, false)
    readonly property color focusColor: root.pressed ? root.pressedColor : root.overlayColor(root.selected, root.hovered, true, false)

    // The color the reaction is painted with: the press colors by the position, then the
    // hover's and the focus's by their fades (TG:626-635)
    readonly property color reactionColor: root.lerpColor(root.lerpColor(root.lerpColor(root.inactivePressedColor, root.activePressedColor, root.position), root.hoverColor, internal.fastOutSlowIn.valueForProgress(hoverFadeController.value)), root.focusColor, internal.fastOutSlowIn.valueForProgress(focusFadeController.value))
    // The radius of the reaction: the splash radius 20 (CBD:124) while hovered or focused,
    // else the press's share of it (TG:636-642)
    readonly property real reactionRadius: root.hovered || root.focused ? 20 : 20 * internal.fastOutSlowIn.valueForProgress(reactionController.value)
    // The reaction is painted while one of its animations is not dismissed (TG:625)
    readonly property bool reactionShown: reactionController.value > 0 || reactionController.animating || hoverFadeController.value > 0 || hoverFadeController.animating || focusFadeController.value > 0 || focusFadeController.animating

    // The box at the painter's t (CB:874-919). From or to false, the box shrinks by one
    // pixel on each side at t 0.5 (CB:761-770); between null and true it keeps its size.
    readonly property bool fromOrToFalse: internal.previousCheckState === Qt.Unchecked || root.checkState === Qt.Unchecked
    readonly property real boxT: root.fromOrToFalse ? root.position : 1
    readonly property real boxInset: 1 - Math.abs(root.boxT - 0.5) * 2
    // _colorAt (CB:772-776)
    readonly property color fillColor: root.boxT >= 0.25 ? root.activeColor : root.lerpColor(root.inactiveColor, root.activeColor, root.boxT * 4)
    // The side: up to t 0.5 BorderSide.lerp from the inactive to the active side, both
    // solid and inside, after that the active side (CB:885-889; flutter:
    // painting/borders.dart:255-276)
    readonly property real sideWidth: root.boxT <= 0.5 ? root.inactiveSideWidth + (root.activeSideWidth - root.inactiveSideWidth) * root.boxT : root.activeSideWidth
    readonly property color sideColor: root.boxT <= 0.5 ? root.lerpColor(root.inactiveSideColor, root.activeSideColor, root.boxT) : root.activeSideColor

    // The mark: what it is and how much of it is drawn (CB:885-918)
    readonly property bool markIsDash: root.fromOrToFalse ? internal.previousCheckState === Qt.PartiallyChecked || root.checkState === Qt.PartiallyChecked : (root.position <= 0.5 ? internal.previousCheckState !== Qt.Checked : root.checkState !== Qt.Checked)
    readonly property real markT: root.fromOrToFalse ? (root.position > 0.5 ? (root.position - 0.5) * 2 : -1) : (root.position <= 0.5 ? 1 - root.position * 2 : (root.position - 0.5) * 2)
    // The points of the stroke, in the item's coordinates: the check mark (CB:818-847) or
    // the dash (CB:849-866) at markT, none where nothing is drawn
    readonly property list<point> markPoints: root.markT < 0 ? [] : (root.markIsDash ? root.dashPoints(root.markT) : root.checkPoints(root.markT))

    // Color.withOpacity keeps 8 bits of the opacity (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:345-348)
    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
    }

    // Color.lerp: each component, the alpha too, on its own, not premultiplied (flutter
    // 3.47.9: engine/src/flutter/lib/ui/painting.dart:424-456)
    function lerpColor(a: color, b: color, t: real): color {
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
    }

    // The resolved overlay color (CBD:85-121) for the given states, with the check box's
    // error and enabled
    function overlayColor(selected: bool, hovered: bool, focused: bool, pressed: bool): color {
        const colors = root.Theme.colorScheme;
        if (root.isError) {
            if (pressed)
                return root.withOpacity(colors.error, 0.1); // CBD:89
            if (hovered)
                return root.withOpacity(colors.error, 0.08); // CBD:92
            if (focused)
                return root.withOpacity(colors.error, 0.1); // CBD:95
        }
        if (selected) {
            if (pressed)
                return root.withOpacity(colors.onSurface, 0.1); // CBD:100
            if (hovered)
                return root.withOpacity(colors.primary, 0.08); // CBD:103
            if (focused)
                return root.withOpacity(colors.primary, 0.1); // CBD:106
            return "#00000000"; // CBD:108
        }
        if (pressed)
            return root.withOpacity(colors.primary, 0.1); // CBD:111
        if (hovered)
            return root.withOpacity(colors.onSurface, 0.08); // CBD:114
        if (focused)
            return root.withOpacity(colors.onSurface, 0.1); // CBD:117
        return "#00000000"; // CBD:119
    }

    // _drawCheck (CB:818-847) without mark insets, whose square is the box of 18: from
    // start to mid while t is below 0.5, then from mid towards end
    function checkPoints(t: real): list<point> {
        const x = root.originX;
        const y = root.originY;
        const size = root.edgeSize;
        const start = Qt.point(x + size * 0.15, y + size * 0.45); // CB:830
        const mid = Qt.point(x + size * 0.4, y + size * 0.7); // CB:831
        const end = Qt.point(x + size * 0.85, y + size * 0.25); // CB:832
        if (t < 0.5) {
            const strokeT = t * 2; // CB:835
            return [start, Qt.point(start.x + (mid.x - start.x) * strokeT, start.y + (mid.y - start.y) * strokeT)];
        }
        const strokeT = (t - 0.5) * 2; // CB:840
        return [start, mid, Qt.point(mid.x + (end.x - mid.x) * strokeT, mid.y + (end.y - mid.y) * strokeT)];
    }

    // _drawDash (CB:849-866): from the middle outwards
    function dashPoints(t: real): list<point> {
        const x = root.originX;
        const y = root.originY + root.edgeSize * 0.5; // CB:859-861
        const start = x + root.edgeSize * 0.2;
        const mid = x + root.edgeSize * 0.5;
        const end = x + root.edgeSize * 0.8;
        return [Qt.point(start + (mid - start) * (1 - t), y), Qt.point(mid + (end - mid) * t, y)];
    }

    // animateToValue (TG:189-206): to a value of null the controller starts again from 0
    function animateToValue() {
        if (root.checkState === Qt.PartiallyChecked)
            positionController.setValue(0);
        positionController.animateTo(root.checkState === Qt.Unchecked ? 0 : 1);
    }

    // The size of the tap target: kMinInteractiveDimension, 8 less for shrinkWrap
    // (CB:549-559; constants.dart:27)
    implicitWidth: root.padded ? Theme.minInteractiveDimension : Theme.minInteractiveDimension - 8
    implicitHeight: root.padded ? Theme.minInteractiveDimension : Theme.minInteractiveDimension - 8

    // didUpdateWidget (CB:456-463)
    onCheckStateChanged: {
        internal.previousCheckState = internal.shownCheckState;
        internal.shownCheckState = root.checkState;
        root.animateToValue();
    }
    // The source's reaction controller runs forward on a press and back at its end
    // (TG:228-235, 252-259)
    onPressedChanged: reactionController.animateTo(root.pressed ? 1 : 0)
    // _handleHoverChanged and _handleFocusHighlightChanged (TG:261-287)
    onHoveredChanged: hoverFadeController.animateTo(root.hovered ? 1 : 0)
    onFocusedChanged: focusFadeController.animateTo(root.focused ? 1 : 0)
    Component.onCompleted: {
        internal.previousCheckState = root.checkState;
        internal.shownCheckState = root.checkState;
        // initState (TG:152-181)
        positionController.setValue(root.checkState === Qt.Unchecked ? 0 : 1);
        hoverFadeController.setValue(root.hovered || root.focused ? 1 : 0);
        focusFadeController.setValue(root.hovered || root.focused ? 1 : 0);
    }

    QtObject {
        id: internal

        property int previousCheckState: Qt.Unchecked
        property int shownCheckState: Qt.Unchecked
        // CurvedAnimation keeps the curve of the direction it started in until the
        // controller comes to rest (flutter: animation/animations.dart:424-434)
        readonly property bool positionCurveReverse: positionController.direction < 0

        // Curves.easeIn, Cubic(0.42, 0.0, 1.0, 1.0) (flutter: animation/curves.dart:1529),
        // and Curves.easeOut, Cubic(0.0, 0.0, 0.58, 1.0) (flutter:
        // animation/curves.dart:1632), the position's curves (TG:157-161)
        readonly property easingCurve easeIn: ({
                type: Easing.BezierSpline,
                bezierCurve: [0.42, 0.0, 1.0, 1.0, 1, 1]
            })
        readonly property easingCurve easeOut: ({
                type: Easing.BezierSpline,
                bezierCurve: [0.0, 0.0, 0.58, 1.0, 1, 1]
            })
        // Curves.fastOutSlowIn, Cubic(0.4, 0.0, 0.2, 1.0) (flutter:
        // animation/curves.dart:1867), the same curve as Easings.legacy: the curve of the
        // reaction and of the fades (TG:163, 169-172, 178-181)
        readonly property easingCurve fastOutSlowIn: ({
                type: Easing.BezierSpline,
                bezierCurve: Easings.legacy
            })
    }

    // _positionController (TG:152-156)
    Controller {
        id: positionController

        duration: 200
    }

    // _reactionController: kRadialReactionDuration (CB:480-481, constants.dart:45)
    Controller {
        id: reactionController

        duration: 100
    }

    // _reactionHoverFadeController and _reactionFocusFadeController (TG:24, 164-177)
    Controller {
        id: hoverFadeController

        duration: 50
    }

    Controller {
        id: focusFadeController

        duration: 50
    }

    // The reaction, below the box (CB:870; TG:643-645)
    Rectangle {
        id: reaction

        x: root.width / 2 - root.reactionRadius
        y: root.height / 2 - root.reactionRadius
        width: 2 * root.reactionRadius
        height: 2 * root.reactionRadius
        radius: root.reactionRadius
        color: root.reactionColor
        visible: root.reactionShown && root.reactionRadius > 0
    }

    // The fill: the rounded rectangle of radius 2 (CBD:133-134), painted as the shape's
    // interior over the whole outer rectangle (CB:807-812; flutter:
    // painting/rounded_rectangle_border.dart:112-121)
    Rectangle {
        id: box

        x: root.originX + root.boxInset
        y: root.originY + root.boxInset
        width: root.edgeSize - root.boxInset * root.strokeWidth
        height: root.edgeSize - root.boxInset * root.strokeWidth
        radius: 2
        color: root.fillColor

        // The side, over the fill: a ring between the outer rounded rectangle and the
        // one moved in by the side's width, whose corners are 2 less round (CB:813-815;
        // flutter: painting/rounded_rectangle_border.dart:124-136). That is the border of
        // a Rectangle, which lies inside its bounds; it is a Rectangle of its own because
        // a Rectangle does not draw its border over its own fill. A side of width 0 is a
        // hairline in the source, here nothing; its color is transparent in every state
        // that has it (CBD:23, 28).
        Rectangle {
            id: side

            anchors.fill: parent
            radius: box.radius
            color: "#00000000"
            border.width: root.sideWidth
            border.color: root.sideColor
            border.pixelAligned: false
            visible: root.sideWidth > 0 && root.sideColor.a > 0
        }
    }

    // The check mark or the dash: a stroke of 2 (the square of the mark is the box,
    // CB:827, 857) in the check color, with Paint's defaults: butt caps, miter joins with
    // the limit 4 (CB:779-784; flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:1490,
    // 1525, 1535)
    Shape {
        id: mark

        anchors.fill: parent
        visible: root.markPoints.length > 0 && root.checkColor.a > 0
        // The renderer that draws the stroke with antialiased edges, as the source's is
        // drawn
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: "transparent"
            strokeColor: root.checkColor
            strokeWidth: root.strokeWidth
            capStyle: ShapePath.FlatCap
            joinStyle: ShapePath.MiterJoin
            miterLimit: 4

            PathPolyline {
                path: root.markPoints
            }
        }
    }

    // The source's AnimationController as far as the painter needs it: a value from 0 to 1
    // that runs linearly towards a target in the share of the duration that is left
    // (flutter: animation/animation_controller.dart:652-669), and the direction it
    // started in, kept until it comes to rest (flutter: animation/animations.dart:424-434)
    component Controller: QtObject {
        id: controller

        property real value: 0
        property int duration: 0
        // 1 while it started forward, -1 while it started in reverse, 0 at rest
        property int direction: 0
        readonly property bool animating: controller.animation.running
        property NumberAnimation animation: NumberAnimation {
            target: controller
            property: "value"
            easing.type: Easing.Linear
            onStopped: controller.direction = 0
        }

        function animateTo(target: real) {
            const kept = controller.animation.running ? controller.direction : 0;
            controller.animation.stop();
            const distance = Math.abs(target - controller.value);
            if (distance === 0)
                return;
            controller.animation.to = target;
            controller.animation.duration = Math.round(controller.duration * distance);
            controller.direction = kept !== 0 ? kept : (target > controller.value ? 1 : -1);
            controller.animation.start();
        }

        // AnimationController.value: stops and comes to rest at the value
        function setValue(value: real) {
            controller.animation.stop();
            controller.direction = 0;
            controller.value = value;
        }
    }
}
