// SPDX-License-Identifier: BSD-3-Clause

// An expansion tile that is open when it is made, with two list tiles in it, at the top of
// the scene. The part container is the tile, header its list tile, row_0 and row_1 the lines
// of the titles in the content.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property Item rows: tile.bodyItem.children[0]

    parts: ({
            container: surface(tile),
            header: surface(tile.headerItem),
            title: text(tile.headerItem.titleItem),
            subtitle: text(tile.headerItem.subtitleItem),
            leading: icon(tile.headerItem.leadingItem),
            arrow: icon(tile.headerItem.trailingItem),
            row_0: text((scene.rows.children[0] as ListTile).titleItem),
            row_1: text((scene.rows.children[1] as ListTile).titleItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ExpansionTile {
        id: tile

        expanded: true
        subtitle: "Supporting text"
        title: "Title"
        width: parent.width

        content: Column {
            ListTile {
                title: "One"
                width: parent.width
            }

            ListTile {
                title: "Two"
                width: parent.width
            }
        }
        leading: Icon {
            name: "bookmark_border"
        }
    }
}
