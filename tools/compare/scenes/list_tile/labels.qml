// SPDX-License-Identifier: BSD-3-Clause

// A list tile with a text at its start and one at its end, without a style of
// their own: enabled, disabled and selected. The disabled one is dimmed, the
// source's enabled false, which leaves the items in the tile usable.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(tile.background),
            title: text(tile.titleItem),
            leading: text(tile.leading),
            trailing: text(tile.trailing)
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
        dimmed: scene.sceneState === "disabled"
        selected: scene.sceneState === "selected"
        title: "Title"

        leading: Label {
            text: "12"
        }
        trailing: Label {
            text: "3:20"
        }
    }
}
