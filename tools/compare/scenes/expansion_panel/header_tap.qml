// SPDX-License-Identifier: BSD-3-Clause

// One closed expansion panel that takes the tap on its whole header: at rest, pressed in the middle
// of the list tile in the header, and with the focus of the keyboard. Parts as in
// expansion_panel/closed.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    target: sceneState === "focused" ? first.tapItem : first.header

    parts: ({
            slice_0: surface(first),
            header_0: surface(first.header),
            title_0: text((first.header as ListTile).titleItem),
            arrow_0: icon(first.expandIconItem.iconItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ExpansionPanelList {
        id: list

        width: parent.width - 32
        x: 16
        y: 16

        ExpansionPanel {
            id: first

            canTapOnHeader: true
            body: ListTile {
                title: "Body"
                subtitle: "Supporting text"
            }
            header: ListTile {
                interactive: false
                title: "First"
            }
        }
    }
}
