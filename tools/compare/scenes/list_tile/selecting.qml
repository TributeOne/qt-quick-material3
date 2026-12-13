// SPDX-License-Identifier: BSD-3-Clause

// A list tile on the way to being selected: its texts go over to the selected color in
// 200 ms. The only state is the time point selecting-0100, half of the way. The tile is first
// shown as it is, and the change begins with the first picture of the scene. The part
// container is the tile's background, title is the line of the title and subtitle the line
// below it.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(tile.background),
            title: text(tile.titleItem),
            subtitle: text(tile.subtitleItem)
        })

    Component.onCompleted: {
        // what is shown before the change, and then the change, without a frame in between
        tile.contentItem.ensurePolished();
        tile.selected = true;
        tile.contentItem.ensurePolished();
    }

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
        subtitle: "Supporting text"
        title: "Title"
    }
}
