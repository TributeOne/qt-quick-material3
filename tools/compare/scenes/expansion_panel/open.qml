// SPDX-License-Identifier: BSD-3-Clause

// Three expansion panels of which the second is open, 16 from the edges of the scene. Parts as in
// expansion_panel/closed, and body, the list tile in the open one.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            slice_0: surface(first),
            header_0: surface(first.header),
            title_0: text((first.header as ListTile).titleItem),
            arrow_0: icon(first.expandIconItem.iconItem),
            slice_1: surface(second),
            header_1: surface(second.header),
            title_1: text((second.header as ListTile).titleItem),
            arrow_1: icon(second.expandIconItem.iconItem),
            slice_2: surface(third),
            header_2: surface(third.header),
            title_2: text((third.header as ListTile).titleItem),
            arrow_2: icon(third.expandIconItem.iconItem),
            body: surface(second.body),
            body_title: text((second.body as ListTile).titleItem)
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

            body: ListTile {
                title: "Body"
                subtitle: "Supporting text"
            }
            header: ListTile {
                interactive: false
                title: "First"
            }
        }

        ExpansionPanel {
            id: second

            expanded: true
            body: ListTile {
                title: "Body"
                subtitle: "Supporting text"
            }
            header: ListTile {
                interactive: false
                title: "Second"
            }
        }

        ExpansionPanel {
            id: third

            body: ListTile {
                title: "Body"
                subtitle: "Supporting text"
            }
            header: ListTile {
                interactive: false
                title: "Third"
            }
        }
    }
}
