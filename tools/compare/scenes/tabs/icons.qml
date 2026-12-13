// SPDX-License-Identifier: BSD-3-Clause

// A bar with a tab of an icon and a text, one of an icon and one of a text, all as high as the
// first.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(bar),
            icon_0: icon(albums.iconItem),
            label_0: text(albums.labelItem),
            icon_1: icon(artists.iconItem),
            label_2: text(tracks.labelItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    TabBar {
        id: bar

        width: scene.width

        TabButton {
            id: albums

            text: "Albums"
            icon.name: "album"
        }

        TabButton {
            id: artists

            icon.name: "person"
        }

        TabButton {
            id: tracks

            text: "Tracks"
        }
    }
}
