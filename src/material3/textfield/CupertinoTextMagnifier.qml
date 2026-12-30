// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Cupertino library (the package cupertino_ui 1.1.8,
// https://github.com/flutter/packages): its CupertinoTextMagnifier and CupertinoMagnifier
// (magnifier.dart), and from the Flutter framework 3.47.9 (https://github.com/flutter/flutter):
// the RawMagnifier they are drawn with and MagnifierController.shiftWithinBounds
// (widgets/magnifier.dart).
// Copyright 2013 The Flutter Authors (cupertino_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick

// The magnifier of a selection on iOS with Theme.StyleControls when no tool shows the system's
// loupe (Theme.selectionLoupe, decision 0024): the inside of TextSelectionHandles and not for
// apps. It is the fallback, a port of what the source draws and does, and no more.
//
// Short references: magnifier.dart of cupertino_ui. It stands where place() puts it, in the
// window's root item above the overlay, so that what it shows (sources, the window's items in
// their order, the overlay with the handles among them) does not hold it: the source shows the
// handles in it on iOS (material_ui: magnifier.dart:45) and puts it above everything
// (flutter: widgets/text_selection.dart:1199-1203).
//
// The lens is 80 by 47.5 (:322), rounded by ellipses of 60 by 50 that the size scales down
// (:261; flutter: painting/rounded_rectangle_border.dart, RRect.scaleRadii), with a border of 2 in
// the theme's primary inside it (:222, :272) and an outer shadow ARGB(25, 0, 0, 0) of blur 11 and
// spread 0.2 (:263-270). It shows the scene at the size it has (magnificationScale 1, :274): the
// middle of the caret's line, below the lens's middle (:359-365, :206-207). It comes in 150 ms,
// easeOut, fading in and rising 26 from below with what it shows kept (:329, :358-372), and goes
// the same way back (flutter: widgets/magnifier.dart, MagnifierController.hide).
Item {
    id: root

    // What is shown, in their order, and the window's color behind them. The items around it but
    // the magnifiers, asked here and not in TextSelectionHandles: the field can go before this is
    // deleted, and what goes with it changes them once more.
    property list<Item> sources: root.parent ? root.itemsOf(root.parent) : []
    property color backdrop: "transparent"
    property color borderColor: "transparent"

    // Whether it shows, and its share of the motion in and out, 0 to 1
    property bool shown: false
    property real progress: 0
    // Where place() put it, and its line's middle there
    property bool placed: false
    property real targetX: 0
    property real targetY: 0
    property real focalAdjustment: 0

    // CupertinoMagnifier.kDefaultSize, kMagnifierAboveFocalPoint (:316, :322)
    readonly property size lensSize: Qt.size(80, 47.5)
    readonly property real aboveFocalPoint: -26
    // CupertinoTextMagnifier's dragResistance, hideBelowThreshold, horizontalScreenEdgePadding
    // (:51-53)
    readonly property real dragResistance: 10
    readonly property real hideBelowThreshold: 48
    readonly property real screenEdgePadding: 10
    // the lens, where it is drawn now, without the shadow: the part container of the comparison
    readonly property Item lensItem: lensBox
    // The point the middle of the lens shows, in the parent: the rise and its shift of what is
    // shown cancel out (:359-365)
    readonly property point focalPoint: Qt.point(root.x + root.lensSize.width / 2, root.y + root.lensSize.height / 2 + root.lensSize.height / 2 - root.aboveFocalPoint + root.focalAdjustment)
    // Going: hide() was called
    property bool dismissing: false
    // It has gone after hide()
    signal gone

    function itemsOf(top: Item): list<Item> {
        const items = [];
        for (let i = 0; i < top.children.length; ++i) {
            const child = top.children[i];
            if (!(child instanceof CupertinoTextMagnifier) && child.visible)
                items.push(child);
        }
        return items;
    }

    // _determineMagnifierPositionAndFocalPoint (:148-209), in the parent's coordinates: the
    // finger, the middle of the caret's line and the window
    function place(gesture: point, lineCenterY: real, bounds: rect) {
        // a finger more than hideBelowThreshold below the line hides it (:154-163)
        if (lineCenterY - gesture.y < -root.hideBelowThreshold) {
            if (root.shown)
                root.show(false);
            return;
        }
        if (!root.shown)
            root.show(true);
        // never above the line's middle, and with a resistance below it (:170-177)
        const lensY = Math.max(lineCenterY, lineCenterY - (lineCenterY - gesture.y) / root.dragResistance);
        const rawX = gesture.x - root.lensSize.width / 2;
        const rawY = lensY - (root.lensSize.height - root.aboveFocalPoint);
        // MagnifierController.shiftWithinBounds within the window less the padding at the
        // sides, and grown above and below (:186-202)
        const left = bounds.x + root.screenEdgePadding;
        const right = bounds.x + bounds.width - root.screenEdgePadding;
        const top = bounds.y - (root.lensSize.height + root.aboveFocalPoint);
        const bottom = bounds.y + bounds.height + (root.lensSize.height + root.aboveFocalPoint);
        let x = rawX;
        if (x < left)
            x = left;
        else if (x + root.lensSize.width > right)
            x = right - root.lensSize.width;
        let y = rawY;
        if (y < top)
            y = top;
        else if (y + root.lensSize.height > bottom)
            y = bottom - root.lensSize.height;
        root.focalAdjustment = lineCenterY - lensY;
        root.targetX = x;
        root.targetY = y;
        if (!root.placed) {
            root.placed = true;
            root.x = x;
            root.y = y;
        }
    }

    // The motion in or out (flutter: widgets/magnifier.dart, MagnifierController)
    function show(shown: bool) {
        root.shown = shown;
        motion.stop();
        motion.from = root.progress;
        motion.to = shown ? 1 : 0;
        motion.duration = 150 * Math.abs(motion.to - root.progress);
        motion.start();
    }

    // Goes the way it came, then says gone()
    function hide() {
        root.dismissing = true;
        if (root.progress <= 0) {
            root.gone();
            return;
        }
        root.show(false);
    }

    // AnimatedPositioned of 45 ms, easeOut (:89, :214-218), after the first place
    x: root.targetX
    y: root.targetY
    width: root.lensSize.width
    height: root.lensSize.height

    Behavior on x {
        enabled: root.placed

        NumberAnimation {
            duration: 45
            // Curves.easeOut, Cubic(0.25, 0.1, 0.25, 1.0)
            easing.type: Easing.Bezier
            easing.bezierCurve: [0.25, 0.1, 0.25, 1, 1, 1]
        }
    }

    Behavior on y {
        enabled: root.placed

        NumberAnimation {
            duration: 45
            easing.type: Easing.Bezier
            easing.bezierCurve: [0.25, 0.1, 0.25, 1, 1, 1]
        }
    }

    NumberAnimation {
        id: motion

        target: root
        property: "progress"
        // CupertinoMagnifier._kInOutAnimationDuration, animationCurve easeOut (:49, :329)
        easing.type: Easing.Bezier
        easing.bezierCurve: [0.25, 0.1, 0.25, 1, 1, 1]

        onFinished: {
            if (root.dismissing && root.progress <= 0)
                root.gone();
        }
    }

    Item {
        id: lensBox

        y: -root.aboveFocalPoint * (1 - root.progress)
        width: root.lensSize.width
        height: root.lensSize.height
    }

    // What the lens shows: the window's items, each taken of the part under the lens
    Item {
        id: scene

        readonly property point corner: root.parent ? Qt.point(root.focalPoint.x - root.lensSize.width / 2, root.focalPoint.y - root.lensSize.height / 2) : Qt.point(0, 0)

        visible: false
        width: root.lensSize.width
        height: root.lensSize.height

        Rectangle {
            anchors.fill: parent
            color: root.backdrop
        }

        Repeater {
            model: root.sources

            ShaderEffectSource {
                required property Item modelData

                width: scene.width
                height: scene.height
                sourceItem: modelData
                sourceRect: root.parent ? root.region(scene.corner, modelData) : Qt.rect(0, 0, 0, 0)
            }
        }
    }

    function region(corner: point, item: Item): rect {
        const at = root.parent.mapToItem(item, corner.x, corner.y);
        return Qt.rect(at.x, at.y, root.lensSize.width, root.lensSize.height);
    }

    ShaderEffectSource {
        id: picture

        visible: false
        sourceItem: scene
        smooth: true
    }

    ShaderEffect {
        id: lens

        // what the shadow reaches beyond the lens: three sigmas and the spread
        readonly property real margin: 22
        readonly property size itemSize: Qt.size(lens.width, lens.height)
        readonly property point shapeOrigin: Qt.point(lens.margin, lens.margin)
        readonly property size shapeSize: root.lensSize
        // Radius.elliptical(60, 50) scaled to fit the size (RRect.scaleRadii): by the smallest
        // of the size over the sum of two radii along each side
        readonly property real radiusScale: Math.min(1, root.lensSize.width / 120, root.lensSize.height / 100)
        readonly property size radii: Qt.size(60 * lens.radiusScale, 50 * lens.radiusScale)
        readonly property color shadowColor: Qt.rgba(0, 0, 0, 25 / 255)
        readonly property color borderColor: root.borderColor
        // the sigma of the blur radius 11 (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:
        // 8712-8719)
        readonly property real shadowSigma: 11 * 0.57735 + 0.5
        readonly property real shadowSpread: 0.2
        readonly property real shadowOuter: 1
        readonly property real hasPicture: 1
        readonly property real borderWidth: 2
        readonly property ShaderEffectSource picture: picture

        x: -lens.margin
        // the lens rises 26 from below while it comes (:367-372)
        y: -lens.margin - root.aboveFocalPoint * (1 - root.progress)
        width: root.lensSize.width + 2 * lens.margin
        height: root.lensSize.height + 2 * lens.margin
        opacity: root.progress
        fragmentShader: "qrc:/qt/qml/Material3/textfield/cupertinoshape.frag.qsb"
    }
}
