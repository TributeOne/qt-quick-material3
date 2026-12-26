// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its TextMagnifier and Magnifier (magnifier.dart), and from
// the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the RawMagnifier they are
// drawn with (widgets/magnifier.dart).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick

// The magnifier of a selection with Theme.StyleControls: the inside of TextSelectionHandles and
// not for apps. It is the lens, as large as material_ui's Magnifier (magnifier.dart:365), and
// stands where its TextMagnifier puts it (place()); its shadow lies outside of it. It hides
// itself while the finger is too far past an end of the line, and is still there then
// (shown, magnifier.dart:185-207, :308-310).
//
// Not ported: the source's controller (magnifier.dart:77-83). It is the framework's own, the
// selection overlay's, which then tells whether the lens shows as magnifierIsVisible (flutter:
// widgets/text_selection.dart:594, :1154, widgets/magnifier.dart:221); neither the framework
// nor material_ui reads that. Here it is shown.
//
// What it shows is the scene under the focal point, 1.25 times as large (magnifier.dart:375), as
// the source's BackdropFilter does with all that is painted before it (flutter:
// widgets/magnifier.dart:625-651). Here that is a picture of source, an item that holds the text
// and not the magnifier, taken of the part around the focal point only, on the window's color
// (backdrop), which is what the source's scene has behind everything.
Item {
    id: root

    // What is magnified, and the color the window has behind it
    property Item source: null
    property color backdrop: "transparent"

    // The offset of the focal point beyond the standard one (additionalFocalPointOffset,
    // magnifier.dart:377-385)
    property point extraFocalOffset: Qt.point(0, 0)
    // Whether the lens shows: not before place() put it, and not while the finger is too far
    // from the line; without an animation (_visibilityController, magnifier.dart:107-112).
    // What draws the lens without a finger sets it (ShaderWays.qml).
    property bool shown: false
    // Where place() put the lens last, and whether it did (_magnifierPosition,
    // magnifier.dart:90-96)
    property bool placed: false
    property real targetX: 0
    property real targetY: 0
    // The lens moves animated, for 70 ms after a jump to another line (magnifier.dart:98-103,
    // :278-297)
    property bool jumping: false

    // The lens, the part container of the comparison: the magnifier without its shadow; null
    // while it is hidden, where the source builds none (magnifier.dart:308-310)
    readonly property Item lensItem: root.shown ? root : null
    // The point the middle of the lens shows, in the parent: kStandardVerticalFocalPointShift
    // below the lens, and the extra offset (magnifier.dart:438-441)
    readonly property point focalPoint: Qt.point(root.x + root.width / 2 + root.extraFocalOffset.x, root.y + root.height / 2 + root.shift + root.height / 2 + root.extraFocalOffset.y)

    // magnifier.dart:372, :375
    readonly property real shift: 22
    readonly property real magnification: 1.25

    // Puts the lens by the rules of the source's TextMagnifier (magnifier.dart:177-304), all in
    // the parent's coordinates: the finger, the middle of the line of the caret, the line's
    // first and last letter, the field and the window. A change of the lens's y lets it move
    // animated for 70 ms; else it moves at once. A finger further from either end of the line
    // than half of what the lens shows hides it, and one that comes back shows it where it
    // belongs at once, on another line too.
    function place(gesture: point, caretCenterY: real, lineLeft: real, lineRight: real, field: rect, bounds: rect) {
        // horizontalMaxFocalPointEdgeInsets (magnifier.dart:182-183)
        const insets = root.width / 2 / root.magnification;
        // magnifier.dart:188-200
        if (gesture.x < lineLeft - insets || gesture.x > lineRight + insets) {
            if (root.shown) {
                // a hidden lens has no jump to animate (magnifier.dart:193-195)
                jump.stop();
                motion.stop();
                root.jumping = false;
                root.shown = false;
            }
            return;
        }
        // magnifier.dart:204-207
        const wasHidden = !root.shown;
        root.shown = true;
        // the finger, kept within the line, and above the caret by the lens and the shift
        const centerX = Math.max(lineLeft, Math.min(gesture.x, lineRight));
        const left = centerX - root.width / 2;
        const top = caretCenterY - root.height - root.shift;
        // MagnifierController.shiftWithinBounds (flutter: widgets/magnifier.dart:327-351)
        let shiftedLeft = left;
        if (left < bounds.x)
            shiftedLeft = bounds.x;
        else if (left + root.width > bounds.x + bounds.width)
            shiftedLeft = bounds.x + bounds.width - root.width;
        let shiftedTop = top;
        if (top < bounds.y)
            shiftedTop = bounds.y;
        else if (top + root.height > bounds.y + bounds.height)
            shiftedTop = bounds.y + bounds.height - root.height;
        // The focal point shows nothing outside the field, or its middle where it is too narrow
        // for that (magnifier.dart:180-183, 245-260), and stays where the lens was before it was
        // pushed into the window (:268-276)
        const middle = shiftedLeft + root.width / 2;
        const focalX = field.width < insets * 2 ? field.x + field.width / 2 : Math.max(field.x + insets, Math.min(middle, field.x + field.width - insets));
        root.extraFocalOffset = Qt.point(focalX - middle, top - shiftedTop);
        // not for a lens that was hidden: it appears at its new place (magnifier.dart:280-284)
        if (root.placed && !wasHidden && shiftedTop !== root.targetY) {
            root.jumping = true;
            jump.restart();
        }
        root.placed = true;
        root.targetX = shiftedLeft;
        root.targetY = shiftedTop;
        motion.stop();
        if (root.jumping) {
            // AnimatedPositioned, linearly from where the lens is (magnifier.dart:317-326)
            moveX.from = root.x;
            moveX.to = shiftedLeft;
            moveY.from = root.y;
            moveY.to = shiftedTop;
            motion.start();
        } else {
            root.x = shiftedLeft;
            root.y = shiftedTop;
        }
    }

    // The part of source the lens shows: as large as the lens over the magnification, around
    // the focal point
    function region(focal: point, source: Item): rect {
        if (!source || !root.parent)
            return Qt.rect(0, 0, 0, 0);
        const width = root.width / root.magnification;
        const height = root.height / root.magnification;
        const corner = root.parent.mapToItem(source, focal.x - width / 2, focal.y - height / 2);
        return Qt.rect(corner.x, corner.y, width, height);
    }

    // Magnifier.kDefaultMagnifierSize (magnifier.dart:365)
    width: 77.37
    height: 37.9
    // magnifier.dart:308-310
    visible: root.shown

    PauseAnimation {
        id: jump

        // TextMagnifier.jumpBetweenLinesAnimationDuration (magnifier.dart:68)
        duration: 70

        onFinished: root.jumping = false
    }

    ParallelAnimation {
        id: motion

        NumberAnimation {
            id: moveX

            target: root
            property: "x"
            duration: 70
        }

        NumberAnimation {
            id: moveY

            target: root
            property: "y"
            duration: 70
        }
    }

    ShaderEffectSource {
        id: picture

        visible: false
        sourceItem: root.source
        sourceRect: root.region(root.focalPoint, root.source)
        // the scene's pixels: the source magnifies what is painted, it does not paint it larger
        textureSize: Qt.size(Math.ceil(root.width / root.magnification * root.Screen.devicePixelRatio), Math.ceil(root.height / root.magnification * root.Screen.devicePixelRatio))
        smooth: true
    }

    ShaderEffect {
        id: lens

        // what the shadow reaches beyond the lens: its offset, its spread and three sigmas
        readonly property real margin: 8
        readonly property size itemSize: Qt.size(lens.width, lens.height)
        readonly property point lensOrigin: Qt.point(lens.margin, lens.margin)
        readonly property size lensSize: Qt.size(root.width, root.height)
        // A RoundedRectangleBorder of radius 40 (magnifier.dart:346, :374), which the rounded
        // rectangle fits to its size (flutter: painting/rounded_rectangle_border.dart:112-121):
        // a stadium
        readonly property real lensRadius: Math.min(40, root.width / 2, root.height / 2)
        readonly property real shadowRadius: Math.min(40, root.width / 2 + lens.shadowSpread, root.height / 2 + lens.shadowSpread)
        readonly property color backdrop: root.backdrop
        // filmColor (magnifier.dart:347)
        readonly property color film: Qt.rgba(158 / 255, 158 / 255, 158 / 255, 8 / 255)
        // shadows (magnifier.dart:348-355); the sigma of the blur radius (flutter 3.47.9:
        // engine/src/flutter/lib/ui/painting.dart:8712-8719)
        readonly property color shadowColor: Qt.rgba(0, 0, 0, 25 / 255)
        readonly property point shadowOffset: Qt.point(0, 2)
        readonly property real shadowSpread: 0.75
        readonly property real shadowSigma: 1.5 * 0.57735 + 0.5
        readonly property ShaderEffectSource source: picture

        x: -lens.margin
        y: -lens.margin
        width: root.width + 2 * lens.margin
        height: root.height + 2 * lens.margin
        fragmentShader: "qrc:/qt/qml/Material3/textfield/magnifier.frag.qsb"
    }
}
