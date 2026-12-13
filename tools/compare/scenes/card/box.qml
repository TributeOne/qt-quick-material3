// SPDX-License-Identifier: BSD-3-Clause

// A card around an empty box of 160 x 72, centered. The part card is the card with its
// margin, container its surface, the card's background.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            card: surface(card),
            container: surface(card.background)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Card {
        id: card

        anchors.alignWhenCentered: false
        anchors.centerIn: parent

        Item {
            implicitHeight: 72
            implicitWidth: 160
        }
    }
}
