// SPDX-License-Identifier: BSD-3-Clause

// The second of three expansion panels on its way, at time points: opening-0100 and closing-0100,
// half of the 200 ms. It is first shown as it is, and the change begins with the first picture of
// the scene. Parts as in expansion_panel/closed.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property bool opens: scene.sceneState.startsWith("opening")

    Component.onCompleted: {
        // what is shown before the change, and then the change, without a frame in between
        list.ensurePolished();
        second.expanded = scene.opens;
    }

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
            arrow_2: icon(third.expandIconItem.iconItem)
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

            expanded: !scene.opens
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
