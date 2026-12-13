// SPDX-License-Identifier: BSD-3-Clause

// A closed expansion tile over the full width of the scene and centered vertically: enabled,
// pressed and disabled. The part container is the tile with the room of its two lines, header
// its list tile, leading and arrow the two icons.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(tile),
            header: surface(tile.headerItem),
            title: text(tile.headerItem.titleItem),
            subtitle: text(tile.headerItem.subtitleItem),
            leading: icon(tile.headerItem.leadingItem),
            arrow: icon(tile.headerItem.trailingItem)
        })
    target: tile.headerItem

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ExpansionTile {
        id: tile

        anchors.alignWhenCentered: false
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        enabled: scene.sceneState !== "disabled"
        subtitle: "Supporting text"
        title: "Title"

        leading: Icon {
            name: "bookmark_border"
        }
    }
}
