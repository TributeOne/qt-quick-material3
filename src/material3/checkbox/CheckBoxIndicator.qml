// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its Checkbox paints (checkbox.dart, the
// painter _CheckboxPainter) with the defaults of Material 3
// (generated/checkbox_defaults_m3.g.dart), and the animations of the framework's
// ToggleableStateMixin and ToggleablePainter (Flutter 3.47.9,
// https://github.com/flutter/flutter: widgets/toggleable.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: what of a check box its springs move, where the mark is kept
// in range and what a disabled one does, from Material's library for Jetpack Compose,
// Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Checkbox.kt), see toggle/togglemotion.h. Copyright
// 2021 The Android Open Source Project. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: CB is checkbox.dart, CBD generated/checkbox_defaults_m3.g.dart, TG
// flutter: widgets/toggleable.dart, CC compose material3: Checkbox.kt.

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
// What moves is computed by a ToggleMotion (toggle/togglemotion.h). The source animates a
// change of the value in 200 ms (TG:21, 152-161): the fill comes in over the first quarter,
// the side gives way to the fill over the first half while the box shrinks by one pixel on
// each side, and the check mark is drawn over the second half while the box grows back
// (CB:761-776, 868-919). The reaction is a circle around the middle of the item, below the
// box (CB:870, TG:620-647): it grows to the splash radius in 100 ms on a press (TG:106,
// 162-163, 228-235) and shrinks on the release; while the check box is hovered or focused it
// has the splash radius at once and fades in within 50 ms (TG:24, 164-181, 640-642).
//
// With Material 3 Expressive (toggle/togglemotion.h) the numbers of the motion's springs are
// drawn in the place of the position, between the source's ends: the fill is the color at
// the share of the box's spring between the inactive and the active one, the side the one at
// the share of the side's spring between the two sides, in the place of the first quarter and
// the first half; the mark is drawn as far as its spring says, from the begin of the way and
// not beyond its end (CC:543-547, 669; a path has no part beyond its length), in the color at
// the share of its color's spring between none and that of a mark, and it stays for 100 ms
// while that fades when the box is unchecked, where the source's is gone at once. Between
// the check and the dash the one is drawn back and the other drawn, the source's way, by the
// share of the morph's spring over its two halves, also from the dash to the check, which the
// source shows at once; Compose bends the one mark into the other (CC:655-659), which is
// another drawing and not ported. A disabled box has the fill and the side of its value at
// once (CC:568-585). The shrinking of the box stays on the position.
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
    // position.value of the source, the t the painter draws with in every case (CB:874-919)
    readonly property real position: motion.position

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
        // with Material 3 Expressive on its way between the two (toggle/togglemotion.h)
        if (motion.springs)
            return root.lerpColor("#00000000", !root.enabled ? colors.surface : root.isError ? colors.onError : colors.onPrimary, motion.checkValue);
        if (!root.enabled)
            return root.selected ? colors.surface : "#00000000"; // CBD:70, 72
        if (root.selected)
            return root.isError ? colors.onError : colors.onPrimary; // CBD:76, 78
        return "#00000000"; // CBD:80
    }

    // The reaction as it is painted: its color (CB:596-637), its radius, the splash radius 20
    // (CBD:124) or the press's share of it, and whether there is one
    readonly property color reactionColor: motion.reactionColor
    readonly property real reactionRadius: motion.reactionRadius
    readonly property bool reactionShown: motion.reactionShown

    // The box at the painter's t (CB:874-919). From or to false, the box shrinks by one
    // pixel on each side at t 0.5 (CB:761-770); between null and true it keeps its size.
    readonly property bool fromOrToFalse: internal.previousCheckState === Qt.Unchecked || root.checkState === Qt.Unchecked
    readonly property real boxT: root.fromOrToFalse ? root.position : 1
    readonly property real boxInset: 1 - Math.abs(root.boxT - 0.5) * 2
    // _colorAt (CB:772-776)
    readonly property color fillColor: motion.springs ? root.lerpColor(root.inactiveColor, root.activeColor, root.enabled ? motion.boxValue : (root.selected ? 1 : 0)) : root.boxT >= 0.25 ? root.activeColor : root.lerpColor(root.inactiveColor, root.activeColor, root.boxT * 4)
    // The side: up to t 0.5 BorderSide.lerp from the inactive to the active side, both
    // solid and inside, after that the active side (CB:885-889; flutter:
    // painting/borders.dart:255-276)
    // With Material 3 Expressive the share of the side's spring (toggle/togglemotion.h)
    readonly property real sideShare: root.enabled ? motion.sideValue : (root.selected ? 1 : 0)
    readonly property real sideWidth: motion.springs ? root.inactiveSideWidth + (root.activeSideWidth - root.inactiveSideWidth) * root.sideShare : root.boxT <= 0.5 ? root.inactiveSideWidth + (root.activeSideWidth - root.inactiveSideWidth) * root.boxT : root.activeSideWidth
    readonly property color sideColor: motion.springs ? root.lerpColor(root.inactiveSideColor, root.activeSideColor, root.sideShare) : root.boxT <= 0.5 ? root.lerpColor(root.inactiveSideColor, root.activeSideColor, root.boxT) : root.activeSideColor

    // The mark: what it is and how much of it is drawn (CB:885-918)
    readonly property bool markIsDash: motion.springs ? motion.morphValue > 0.5 : root.fromOrToFalse ? internal.previousCheckState === Qt.PartiallyChecked || root.checkState === Qt.PartiallyChecked : (root.position <= 0.5 ? internal.previousCheckState !== Qt.Checked : root.checkState !== Qt.Checked)
    readonly property real markT: motion.springs ? root.springMarkT(motion.markValue, motion.morphValue) : root.fromOrToFalse ? (root.position > 0.5 ? (root.position - 0.5) * 2 : -1) : (root.position <= 0.5 ? 1 - root.position * 2 : (root.position - 0.5) * 2)
    // The points of the stroke, in the item's coordinates: the check mark (CB:818-847) or
    // the dash (CB:849-866) at markT, none where nothing is drawn
    readonly property list<point> markPoints: root.markT < 0 ? [] : (root.markIsDash ? root.dashPoints(root.markT) : root.checkPoints(root.markT))
    // What the stroke along them covers, the shape that is filled (checkmarkoutline.h)
    readonly property list<point> markOutline: CheckMarkOutline.of(root.markPoints, root.strokeWidth / 2)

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

    // The mark of Material 3 Expressive: as much as its spring says, of the check up to the
    // half of the morph and of the dash from there; nothing where none is drawn
    function springMarkT(mark: real, morph: real): real {
        const t = Math.min(1, mark) * (morph <= 0.5 ? 1 - 2 * morph : 2 * morph - 1);
        return t > 0 ? t : -1;
    }

    // The size of the tap target: kMinInteractiveDimension, 8 less for shrinkWrap
    // (CB:549-559; constants.dart:27)
    implicitWidth: root.padded ? Theme.minInteractiveDimension : Theme.minInteractiveDimension - 8
    implicitHeight: root.padded ? Theme.minInteractiveDimension : Theme.minInteractiveDimension - 8

    // The fill and the side of a box that becomes enabled or disabled are there at once, with
    // Material 3 Expressive too (CC:568-585)
    onEnabledChanged: motion.settleColors()
    // didUpdateWidget (CB:456-463)
    onCheckStateChanged: {
        internal.previousCheckState = internal.shownCheckState;
        internal.shownCheckState = root.checkState;
    }
    Component.onCompleted: {
        internal.previousCheckState = root.checkState;
        internal.shownCheckState = root.checkState;
    }

    QtObject {
        id: internal

        property int previousCheckState: Qt.Unchecked
        property int shownCheckState: Qt.Unchecked
    }

    ToggleMotion {
        id: motion

        checkState: root.checkState
        hovered: root.hovered
        focused: root.focused
        pressed: root.pressed
        isError: root.isError
        colorScheme: root.Theme.colorScheme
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
    // 1525, 1535). It is drawn as the filled outline of that stroke, not as a stroke of the
    // shape, whose ends Qt does not smooth (checkmarkoutline.h).
    Shape {
        id: mark

        anchors.fill: parent
        visible: root.markPoints.length > 0 && root.checkColor.a > 0
        // The renderer that draws the mark with antialiased edges, as the source's is
        // drawn
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: root.checkColor
            strokeColor: "transparent"
            strokeWidth: -1

            PathPolyline {
                path: root.markOutline
            }
        }
    }
}
