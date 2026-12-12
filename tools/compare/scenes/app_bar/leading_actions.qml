// SPDX-License-Identifier: BSD-3-Clause

// An app bar with a BackButton as leading, the title "Title" and two
// actions: an IconButton with bookmark_border and a PopupMenuButton with its
// default icon. With two actions the title starts after the leading slot on
// every platform. The part container is the bar's background, title the line
// of the title, leading, action_0 and action_1 the squares of the three
// icons.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(bar.background),
            title: text(bar.titleItem),
            leading: icon(back.iconItem),
            action_0: icon(bookmark.iconItem),
            action_1: icon(more.iconItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    AppBar {
        id: bar

        width: parent.width
        title: "Title"

        leading: BackButton {
            id: back
        }

        IconButton {
            id: bookmark

            icon.name: "bookmark_border"
        }

        PopupMenuButton {
            id: more
        }
    }
}
