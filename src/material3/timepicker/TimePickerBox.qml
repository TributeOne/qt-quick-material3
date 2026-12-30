// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the Material and the InkWell
// of the buttons of its time picker (time_picker.dart, ink_well.dart), in the colors of its
// ThemeData (theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The fill, the ink and the border of a button of a TimePicker, its background. Not for apps.
//
// The source's InkWell has no colors of its own here (time_picker.dart:384-391, 807-814), so the
// highlights and the splash are those of the theme (ink_well.dart:1073-1078, 1133-1135;
// theme_data.dart:563-564, 597-598), and the colors that the defaults have for a control that is
// hovered, focused or pressed are never asked for: only the selected state is given to them
// (time_picker.dart:363-377, 780-793).
Rectangle {
    id: root

    required property T.AbstractButton control
    property bool hovered: false
    // The border, none by default
    property bool outlined: false
    property real outlineWidth: 1 // generated/time_picker_defaults_m3.g.dart:35-37
    property color outlineColor: root.Theme.colorScheme.outline

    // The control gives it its Keys.onPressed (ink/TapDown.qml)
    readonly property alias tapDown: tapDown
    readonly property alias stateLayer: stateLayer
    readonly property alias pressLayer: pressLayer

    // Whether a Flickable around it has more than it shows, which makes the tap down of a finger
    // late (flutter: widgets/scroll_physics.dart:218-227, widgets/scrollable.dart:776-787)
    readonly property bool scrolls: {
        for (let item = root.control.parent; item; item = item.parent) {
            const scroller = item as Flickable;
            if (scroller !== null && scroller.interactive && (scroller.contentWidth > scroller.width || scroller.contentHeight > scroller.height))
                return true;
        }
        return false;
    }

    antialiasing: true

    TapDown {
        id: tapDown

        control: root.control
        fingerWaits: root.scrolls
        onCanceled: pressLayer.cancel()
        onConfirmed: pressLayer.confirm()
    }

    StateLayer {
        id: stateLayer

        anchors.fill: parent
        topLeftRadius: root.topLeftRadius
        topRightRadius: root.topRightRadius
        bottomLeftRadius: root.bottomLeftRadius
        bottomRightRadius: root.bottomRightRadius
        color: root.Theme.dark ? "#ffffff" : "#000000"
        hoverOpacity: 0.04
        focusOpacity: 0.12
        hovered: root.hovered
        focused: root.control.visualFocus
    }

    StateLayer {
        id: pressLayer

        anchors.fill: parent
        topLeftRadius: root.topLeftRadius
        topRightRadius: root.topRightRadius
        bottomLeftRadius: root.bottomLeftRadius
        bottomRightRadius: root.bottomRightRadius
        color: root.Theme.dark ? "#40cccccc" : "#66bcbcbc"
        rippleColor: root.Theme.dark ? "#40cccccc" : "#66c8c8c8"
        pressedOpacity: 1
        pressed: tapDown.down
        pressX: root.control.pressX - root.x
        pressY: root.control.pressY - root.y
    }

    Outline {
        anchors.fill: parent
        visible: root.outlined
        color: root.outlineColor
        strokeWidth: root.outlineWidth
        topLeftRadius: root.topLeftRadius
        topRightRadius: root.topRightRadius
        bottomLeftRadius: root.bottomLeftRadius
        bottomRightRadius: root.bottomRightRadius
    }
}
