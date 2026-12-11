// SPDX-License-Identifier: BSD-3-Clause

// A three-line list tile: a title and two lines of supporting text, over the
// full width of the scene and centered vertically. The original's tile has a
// tap handler; a delegate is always clickable. The part container is the
// tile's background, title is the line of the title and subtitle the box of
// both lines below it.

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
        isThreeLine: true
        subtitle: "Supporting text\nSecond line"
        title: "Title"
    }
}
