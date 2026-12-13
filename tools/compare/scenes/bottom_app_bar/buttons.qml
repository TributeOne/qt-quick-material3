// SPDX-License-Identifier: BSD-3-Clause

// A bottom app bar with two icon buttons at its start, over the whole scene, 360 x 80. The
// part container is the bar's background, icon_0 and icon_1 the squares of the icons.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(bar.background),
            icon_0: icon(menu.iconItem),
            icon_1: icon(search.iconItem)
        })

    BottomAppBar {
        id: bar

        anchors.bottom: parent.bottom
        width: parent.width

        Row {
            anchors.verticalCenter: parent.verticalCenter

            IconButton {
                id: menu

                icon.name: "menu"
            }

            IconButton {
                id: search

                icon.name: "search"
            }
        }
    }
}
