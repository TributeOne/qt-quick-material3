// SPDX-License-Identifier: BSD-3-Clause

// The tile of expansion_tile/open on its way, at time points: opening-0100 and closing-0100,
// half of the 200 ms. It is first shown as it is, and the change begins with the first picture
// of the scene. Parts as in expansion_tile/open.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property bool opens: scene.sceneState.startsWith("opening")

    parts: ({
            container: surface(tile),
            header: surface(tile.headerItem),
            title: text(tile.headerItem.titleItem),
            subtitle: text(tile.headerItem.subtitleItem),
            leading: icon(tile.leading)
        })

    Component.onCompleted: {
        // what is shown before the change, and then the change, without a frame in between
        tile.ensurePolished();
        tile.expanded = scene.opens;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ExpansionTile {
        id: tile

        expanded: !scene.opens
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
