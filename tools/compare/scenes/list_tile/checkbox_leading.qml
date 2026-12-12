// SPDX-License-Identifier: BSD-3-Clause

// A list tile with a check box at its start and no content padding, as in a
// dialog, over the full width of the scene and centered vertically: off in
// the state enabled, on in the state selected. The part container is the
// tile's background, title is the line of the title and leading is the box of
// the check box, 40 x 40 with the shrink-wrapped tap target size.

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
        controlAffinity: CheckboxListTile.Leading
        leftPadding: 0
        rightPadding: 0
        checked: scene.sceneState === "selected"
        title: "Title"
    }
}
