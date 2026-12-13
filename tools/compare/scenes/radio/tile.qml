// SPDX-License-Identifier: BSD-3-Clause

// A list tile with a radio button at its start (the default affinity), over the full width of
// the scene and centered vertically: off, and on in the state selected. The part container is
// the tile's background, title the line of the title, leading the box of the radio button.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(tile.background),
            title: text(tile.titleItem),
            leading: surface(tile.leadingItem)
        })
    target: tile

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    RadioListTile {
        id: tile

        anchors.alignWhenCentered: false
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        checked: scene.sceneState === "selected"
        title: "Title"
    }
}
