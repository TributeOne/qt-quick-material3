// SPDX-License-Identifier: BSD-3-Clause

// An outlined card with the two list tiles of rows.qml, the first of them hovered or pressed:
// its outline lies over the ink. The parts are those of rows.qml.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            card: surface(card),
            container: surface(card.background),
            title_0: text(first.titleItem),
            title_1: text(second.titleItem)
        })
    target: first

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Card {
        id: card

        anchors.alignWhenCentered: false
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        variant: Card.Outlined

        Column {
            width: parent.width

            ListTile {
                id: first

                title: "First"
                width: parent.width
            }

            ListTile {
                id: second

                title: "Second"
                width: parent.width
            }
        }
    }
}
