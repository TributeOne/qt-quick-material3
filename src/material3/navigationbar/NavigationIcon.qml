// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the icon of a destination of its NavigationBar
// (navigation_bar.dart) and of its NavigationRail (navigation_rail.dart) with the
// NavigationIndicator behind it, and the InkResponse that draws its ink there (ink_well.dart,
// theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The icon box of a destination: the indicator, the ink and the icon, one over the other, and
// nothing an app uses. NavigationDestination.qml and NavigationRailDestination.qml share it and
// say what is the same in it and what is not; it may change with them at any time.
//
// It is as large as the indicator (NavigationMotion). The indicator is a stadium that motion
// scales in its width about its middle (navigation_bar.dart:858-913); it lies under the ink and
// the ink under the icon, as ink on a Material does. The ink has the colors of an InkResponse
// without overlayColor (ink_well.dart:1076-1078, 1132-1135): hover and focus black or white at
// the theme's opacities (theme_data.dart:563-564), while pressed highlightColor and the ripple
// in splashColor, of both the alpha is the opacity. An item declared in it lies over that ink
// and under the icon.
Item {
    id: root

    required property T.AbstractButton control
    required property NavigationMotion motion

    property color indicatorColor: root.Theme.colorScheme.secondaryContainer
    // Whether there is an indicator at all; without one the ink is a rectangle
    property bool hasIndicator: true

    // The ink. inkShift is how far it lies beside the indicator, in x, inkDrop how far below it
    property real inkShift: 0
    property real inkDrop: 0
    property real hoverOpacity: 0.04 // theme_data.dart:564
    property color highlightColor: "#00000000"
    property color splashColor
    // Whether a finger's tap has a rival in the source's gesture arena (see inkPress)
    property bool fingerWaits: false

    property string iconName
    property color iconColor
    property real iconY: (root.height - iconPart.height) / 2

    readonly property Item indicatorItem: root.hasIndicator && root.motion.indicatorShown ? indicator : null
    readonly property Item iconItem: iconPart
    readonly property bool hovered: sensor.hovered

    // The control's Keys.onPressed: Space presses the control, not a pointer. The key is left to
    // the template.
    function notePress(event: KeyEvent): void {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat)
            inkPress.key = true;
        event.accepted = false;
    }

    implicitWidth: root.motion.indicatorWidth
    implicitHeight: root.motion.indicatorHeight

    // The hover of a mouse, never that of a finger; the control's own hovered is not used
    HoverSensor {
        id: sensor

        target: root.control
        enabled: root.control.enabled
    }

    // The press the ink shows: the source's tap down. The InkResponse's GestureDetector calls
    // handleTapDown on it (ink_well.dart:1471), which starts the splash (ink_well.dart:1212-1214,
    // 1249-1271). Where another recognizer wants the finger too (fingerWaits), its tap down is
    // late: the arena is not decided at the press, and the tap recognizer tells of the tap down
    // at its deadline (flutter 3.47.9: gestures/tap.dart:212, didExceedDeadline and _checkDown
    // at 343-345 and 370-376), kPressTimeout, 100 ms (gestures/constants.dart:14). A finger
    // lifted before the deadline sweeps the arena (gestures/binding.dart:542), whose first
    // member, the tap, wins (gestures/arena.dart:157-177) and tells of the tap down and the tap
    // together (gestures/tap.dart:348-354, 370-385). A mouse has the tap down at once; the keys
    // and the press of assistive technology press the destination in its middle, where the
    // template puts their press, and start the splash at once (ink_well.dart:921-926).
    QtObject {
        id: inkPress

        // Whether the ink shows the press
        property bool down: false
        // A finger was lifted before the deadline: the tap down comes with the release
        property bool pending: false
        // Space pressed the control, not a pointer
        property bool key: false
    }

    SequentialAnimation {
        id: pressTimeout

        PauseAnimation {
            duration: 100 // kPressTimeout (flutter 3.47.9: gestures/constants.dart:14)
        }

        ScriptAction {
            script: inkPress.down = true
        }
    }

    // Only a release is a tap (StateLayer.confirm)
    Connections {
        function onDownChanged() {
            if (root.control.down) {
                if (root.fingerWaits && PointerWatch.finger && !inkPress.key)
                    pressTimeout.restart();
                else
                    inkPress.down = true;
                return;
            }
            inkPress.pending = pressTimeout.running;
            pressTimeout.stop();
            inkPress.key = false;
            inkPress.down = false;
            pressLayer.cancel();
        }

        function onReleased() {
            if (inkPress.pending) {
                inkPress.pending = false;
                inkPress.down = true;
                inkPress.down = false;
            }
            pressLayer.confirm();
        }

        function onCanceled() {
            inkPress.pending = false;
        }

        target: root.control
    }

    // NavigationIndicator (navigation_bar.dart:858-913): scaled in x about its middle
    Rectangle {
        id: indicator

        width: root.width
        height: root.height
        radius: Shapes.full // StadiumBorder
        color: root.indicatorColor
        visible: root.hasIndicator && root.motion.indicatorShown
        // 1; with Material 3 Expressive it fades (navigationmotion.h)
        opacity: root.motion.indicatorOpacity
        // The source's paints are antialiased (flutter 3.47.9:
        // engine/src/flutter/lib/ui/painting.dart:1381-1387)
        antialiasing: true
        transform: Scale {
            origin.x: indicator.width / 2
            xScale: root.motion.indicatorScale
        }
    }

    // Hover and focus (ink_well.dart:1076-1078)
    StateLayer {
        x: root.inkShift
        y: root.inkDrop
        width: root.width
        height: root.height
        radius: root.hasIndicator ? Shapes.full : 0
        enabled: root.control.enabled
        // theme_data.dart:563-564
        color: root.Theme.dark ? "#ffffff" : "#000000"
        hoverOpacity: root.hoverOpacity
        focusOpacity: 0.12 // theme_data.dart:563
        hovered: sensor.hovered
        focused: root.control.visualFocus
    }

    // The press: the highlight and the ripple (ink_well.dart:1076, 1132-1135)
    StateLayer {
        id: pressLayer

        objectName: "pressLayer"
        x: root.inkShift
        y: root.inkDrop
        width: root.width
        height: root.height
        radius: root.hasIndicator ? Shapes.full : 0
        enabled: root.control.enabled
        color: root.highlightColor
        rippleColor: root.splashColor
        pressedOpacity: 1
        pressed: inkPress.down
        // the point in this layer, through the content item and the box in it
        pressX: root.control.pressX - root.control.leftPadding - root.x - root.inkShift
        pressY: root.control.pressY - root.control.topPadding - root.y - root.inkDrop
    }

    Icon {
        id: iconPart

        z: 1
        x: (root.width - iconPart.width) / 2
        y: root.iconY
        size: 24
        name: root.iconName
        color: root.iconColor
    }
}
