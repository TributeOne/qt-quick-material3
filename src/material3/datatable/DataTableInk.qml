// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the InkWell and the
// TableRowInkWell in its DataTable paint (data_table.dart, ink_well.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The ink of a DataTableButton, made when it is first needed (ink/inkonneed.h). Not for apps. It
// lies in the row or in the table and not in the button, below the color of the row: the source
// paints it on the Material that is behind the table.
//
// The colors are those the app gave for the states (statecolors.h), otherwise the theme's, as in
// ListTileBackground.qml.
Item {
    id: root

    required property InkOnNeed ink

    readonly property DataTableButton button: root.ink.control as DataTableButton
    readonly property DataTablePart part: root.button?.part ?? null
    readonly property StateColors colors: root.part?.stateColors ?? null
    readonly property bool ofRow: root.part === root.parent
    readonly property color hoverColor: root.stateColor(root.colors?.hovered, root.Theme.dark ? Qt.rgba(1, 1, 1, 0.04) : Qt.rgba(0, 0, 0, 0.04)) // theme_data.dart:564
    readonly property color focusColor: root.stateColor(root.colors?.focused, root.Theme.dark ? Qt.rgba(1, 1, 1, 0.12) : Qt.rgba(0, 0, 0, 0.12)) // theme_data.dart:563
    readonly property color highlightColor: root.stateColor(root.colors?.pressed, root.Theme.dark ? "#40cccccc" : "#66bcbcbc") // theme_data.dart:597
    readonly property color splashColor: root.stateColor(root.colors?.pressed, root.Theme.dark ? "#40cccccc" : "#66c8c8c8") // theme_data.dart:598

    // The parts, for tests
    readonly property alias hoverItem: hover
    readonly property alias focusItem: focus
    readonly property alias pressLayer: pressLayer

    function stateColor(own: var, theme: color): color {
        return own?.valid ? own : root.colors?.base.valid ? root.colors.base : theme;
    }

    // Hovered and focused fade in 50 ms (ink_well.dart:1038-1040), in a row not at all
    // (data_table.dart:871-877)
    component Highlight: Rectangle {
        id: highlight

        required property bool shown

        width: root.width
        height: root.height
        opacity: highlight.shown ? 1 : 0
        visible: highlight.opacity > 0

        Behavior on opacity {
            enabled: !root.ofRow

            NumberAnimation {
                duration: 50
            }
        }
    }

    z: -1
    x: root.ofRow ? 0 : root.part?.x ?? 0
    y: root.ofRow ? 0 : root.part?.y ?? 0
    width: root.part?.width ?? 0
    height: root.part?.height ?? 0
    containmentMask: NoPointer {}

    Highlight {
        id: focus

        color: root.focusColor
        shown: root.ink.begun && (root.button?.visualFocus ?? false)
    }

    Highlight {
        id: hover

        color: root.hoverColor
        shown: root.ink.begun && root.ink.hovered
    }

    StateLayer {
        id: pressLayer

        anchors.fill: parent
        color: root.highlightColor
        rippleColor: root.splashColor
        pressedOpacity: 1
        pressed: root.ink.begun && (root.button?.down ?? false) && !root.button.held
        pressX: root.button?.pressX ?? 0
        pressY: root.button?.pressY ?? 0
    }

    Connections {
        // only a release is a tap (StateLayer.confirm)
        function onDownChanged() {
            if (!root.button.down)
                pressLayer.cancel();
        }

        function onHeldChanged() {
            if (root.button.held)
                pressLayer.cancel();
        }

        function onReleased() {
            if (!root.button.held)
                pressLayer.confirm();
        }

        target: root.button
    }
}
