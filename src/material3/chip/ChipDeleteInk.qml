// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the highlights and the splash of the InkWell around
// the delete icon of its RawChip (chip.dart:1291-1297, ink_well.dart, ink_highlight.dart,
// ink_ripple.dart), in the colors of its ThemeData (theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// What shows that the delete button of a chip is hovered, focused or pressed. Not for apps:
// a ChipContainer makes it with the first hover, focus or press of the chip's delete button
// (ChipDeleteButton.qml) and lets it go with the button. The references C and TD below are
// chip.dart and theme_data.dart.
//
// It lies in the container as the chip's own ink does (ChipInk.qml), over the fill and below
// the content and the Material's side: the source's delete button is an InkWell, which
// paints on the chip's Material. The InkWell is given no color, so the colors are the
// theme's, as the chip's (ChipContainer.qml).
// - The highlights are circles in the box of the InkWell, which is the icon's 18: customBorder
//   is a CircleBorder (C:1296; ink_highlight.dart:103-107, 132). Two layers, since the
//   pressed highlight has a color of its own.
// - The splash is not held in that box: it has a radius of 0.45 of the chip's 32, 14.4
//   (C:38, 1293), and a factory that leaves the box out (C:1295, 2343-2374), so it grows
//   from 0.3 of that radius to 5 more than it (ink_ripple.dart:158). It begins where the
//   pointer is, seen from the container, and moves to the icon's middle (ink_ripple.dart:
//   239-244): the chip hands every tap in the delete button on to that middle (C:1900-1908),
//   but only the hit test, and the splash is given the pointer's own place
//   (ink_well.dart:1123-1126, 1254-1266; flutter 3.47.9: gestures/tap.dart:722-724). A press
//   of the keyboard begins in the icon's middle (ink_well.dart:1257-1262). The Material
//   cuts it at its own rectangle (material.dart:622); that is the third layer, which fills
//   the container. The splash does not reach the container's round corners.
//
// The layers have their size before they are told the state they were made for (begun), as
// those of ChipInk.
Item {
    id: root

    required property ChipContainer container
    property bool begun: false

    // The delete button, gone a moment before this item is
    readonly property ChipDeleteButton button: root.container.deleteButton
    // The box of the InkWell: the icon's
    readonly property rect box: root.container.deleteIconRect
    // InkWell.radius (C:1293): _kChipHeight (C:38) times 0.45. The source adds the vertical
    // padding of a chip that was given one of its own, which the style cannot tell from the
    // default's.
    readonly property real splashRadius: 32 * 0.45

    // The parts, for tests
    readonly property alias stateLayer: stateLayer
    readonly property alias pressLayer: pressLayer
    readonly property alias splashLayer: splashLayer

    Component.onCompleted: root.begun = true

    // hovered and focused
    StateLayer {
        id: stateLayer

        x: root.box.x
        y: root.box.y
        width: root.box.width
        height: root.box.height
        radius: stateLayer.width / 2
        color: root.Theme.dark ? "#ffffff" : "#000000" // TD:561-562
        hoverOpacity: 0.04 // TD:562
        focusOpacity: 0.12 // TD:561
        hovered: root.begun && (root.button?.mouseOver ?? false)
        focused: root.begun && (root.button?.visualFocus ?? false)
    }

    // the highlight of the press, without a splash of its own
    StateLayer {
        id: pressLayer

        x: root.box.x
        y: root.box.y
        width: root.box.width
        height: root.box.height
        radius: pressLayer.width / 2
        // highlightColor (TD:595); its alpha is the opacity
        color: root.Theme.dark ? "#40cccccc" : "#66bcbcbc"
        rippleColor: "#00000000"
        pressedOpacity: 1
        pressed: root.begun && (root.button?.inkDown ?? false)
    }

    // the splash of the press, without a highlight
    StateLayer {
        id: splashLayer

        // a square whose half diagonal is the splash's radius, around the icon's middle
        readonly property real half: root.splashRadius / Math.SQRT2
        readonly property real middleX: root.box.x + root.box.width / 2
        readonly property real middleY: root.box.y + root.box.height / 2
        // The button's place of the press, seen from the container: both are in the chip,
        // the button in its Loader
        readonly property Item place: root.button?.parent ?? null
        readonly property bool atPointer: root.button !== null && splashLayer.place !== null && !root.button.inkByKey
        readonly property real pointerX: splashLayer.atPointer ? splashLayer.place.x + root.button.x + root.button.pressX - root.container.x : 0
        readonly property real pointerY: splashLayer.atPointer ? splashLayer.place.y + root.button.y + root.button.pressY - root.container.y : 0

        anchors.fill: parent
        radius: root.container.radius
        color: "#00000000"
        // splashColor (TD:596), for the ripple (ink_well.dart:1132-1135)
        rippleColor: root.Theme.dark ? "#40cccccc" : "#66c8c8c8"
        pressedOpacity: 1
        pressed: root.begun && (root.button?.inkDown ?? false)
        pressX: splashLayer.atPointer ? splashLayer.pointerX : splashLayer.middleX
        pressY: splashLayer.atPointer ? splashLayer.pointerY : splashLayer.middleY
        rippleRect: Qt.rect(splashLayer.middleX - splashLayer.half, splashLayer.middleY - splashLayer.half, 2 * splashLayer.half, 2 * splashLayer.half)
    }

    Connections {
        function onInkCanceled() {
            pressLayer.cancel();
            splashLayer.cancel();
        }

        function onInkConfirmed() {
            pressLayer.confirm();
            splashLayer.confirm();
        }

        target: root.button
    }
}
