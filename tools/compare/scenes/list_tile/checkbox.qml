// SPDX-License-Identifier: BSD-3-Clause

// A list tile with a check box at its end (the default affinity), over the
// full width of the scene and centered vertically: off in the state enabled,
// on in the state selected. The original's tile has a change handler in both
// states, so it is enabled. The part container is the tile's background,
// title is the line of the title and trailing is the box of the check box,
// 40 x 40 with the shrink-wrapped tap target size.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(tile.background),
            title: text(tile.titleItem),
            trailing: surface(tile.trailingItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    CheckboxListTile {
        id: tile

        anchors.alignWhenCentered: false
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        checked: scene.sceneState === "selected"
        title: "Title"
    }
}
