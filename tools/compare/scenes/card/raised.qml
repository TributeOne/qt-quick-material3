// SPDX-License-Identifier: BSD-3-Clause

// A card with a color, an elevation, a radius and a margin of its own around an empty box of
// 160 x 72, centered, as on the gallery's page. The parts are those of box.qml.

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
        color: scene.Theme.colorScheme.secondaryContainer
        elevation: 6
        radius: 28
        margin: 12

        Item {
            implicitHeight: 72
            implicitWidth: 160
        }
    }
}
