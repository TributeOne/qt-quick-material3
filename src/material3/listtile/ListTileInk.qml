// SPDX-License-Identifier: BSD-3-Clause

import QtQuick
import QtQuick.Templates as T
import Material3

// The ink that a ListTileSurface makes for its tile (InkOnNeed): the feedback of
// ListTileBackground, from the moment it is in its place on. Not for apps.
ListTileBackground {
    id: root

    required property InkOnNeed ink
    readonly property T.AbstractButton control: root.ink.control as T.AbstractButton

    anchors.fill: parent
    interactive: (root.parent as ListTileSurface)?.interactive ?? true
    hovered: root.ink.begun && root.ink.hovered
    focused: root.ink.begun && root.interactive && root.control.visualFocus
    pressed: root.ink.begun && root.control.down
    pressX: root.control.pressX
    pressY: root.control.pressY

    Connections {
        // only a release is a tap (StateLayer.confirm)
        function onDownChanged() {
            if (!root.control.down)
                root.cancel();
        }

        function onReleased() {
            root.confirm();
        }

        target: root.control
    }
}
