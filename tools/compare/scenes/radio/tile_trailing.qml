// SPDX-License-Identifier: BSD-3-Clause

// The same with the radio button at the end.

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
        controlAffinity: RadioListTile.Trailing
        checked: scene.sceneState === "selected"
        title: "Title"
    }
}
