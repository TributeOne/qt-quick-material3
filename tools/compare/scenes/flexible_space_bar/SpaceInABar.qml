// SPDX-License-Identifier: BSD-3-Clause

// The scenes flexible_space_bar/*: a FlexibleSpaceBar with the extents of a bar 200 high that
// collapses to 56, at the top of the scene and as high as the bar is, or higher where it is
// stretched. Its background is a block in tertiaryContainer with a line in tertiary, 20 high, at
// its middle: the parts background and mark. The title is no part, since it is drawn scaled.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias space: space
    property real extent: 200
    // The background is measured where it does not reach out of the scene, and the collapsed bar
    // has none to measure
    readonly property bool whole: scene.extent === 200

    parts: scene.whole ? {
        background: surface(block),
        mark: surface(line)
    } : scene.extent === 56 ? {} : {
        mark: surface(line)
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    FlexibleSpaceBar {
        id: space

        height: scene.extent
        title: "Title"
        width: parent.width

        background: Rectangle {
            id: block

            color: scene.Theme.colorScheme.tertiaryContainer

            Rectangle {
                id: line

                color: scene.Theme.colorScheme.tertiary
                height: 20
                width: parent.width
                y: (parent.height - 20) / 2
            }
        }
        settings: FlexibleSpaceBarSettings {
            currentExtent: scene.extent
            maxExtent: 200
            minExtent: 56
        }
    }
}
