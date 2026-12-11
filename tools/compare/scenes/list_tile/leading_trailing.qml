// SPDX-License-Identifier: BSD-3-Clause

// A list tile with an icon before and an icon after its title, over the full
// width of the scene and centered vertically. The original's tile has a tap
// handler; a delegate is always clickable. The part container is the tile's
// background, title is the line of the title, leading and trailing are the
// two icons themselves, as in the original: the tile hands out the items it
// was given.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(tile.background),
            title: text(tile.titleItem),
            leading: icon(tile.leadingItem),
            trailing: icon(tile.trailingItem)
        })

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
        title: "Title"

        leading: Icon {
            name: "bookmark_border"
        }
        trailing: Icon {
            name: "more_vert"
        }
    }
}
