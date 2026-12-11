// SPDX-License-Identifier: BSD-3-Clause

// A list tile with a title, over the full width of the scene and centered
// vertically: enabled, hovered, focused, pressed, disabled and selected. The
// original's tile has a tap handler in every state; a delegate is always
// clickable. The part container is the tile's background, title is the line
// of the title.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(tile.background),
            title: text(tile.titleItem)
        })
    target: tile

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ListTile {
        id: tile

        anchors.alignWhenCentered: false
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        enabled: scene.sceneState !== "disabled"
        selected: scene.sceneState === "selected"
        title: "Title"
    }
}
