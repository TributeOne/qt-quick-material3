// SPDX-License-Identifier: BSD-3-Clause

// A card with two list tiles over the full width of the scene: at rest, and with the first
// one hovered and pressed, whose ink covers the card's upper corners. The part card is the
// card with its margin, container its surface, title_0 and title_1 the lines of the titles.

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
