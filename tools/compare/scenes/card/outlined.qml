// SPDX-License-Identifier: BSD-3-Clause

// The outlined card around an empty box of 160 x 72, centered. The parts are those of box.qml.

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
        variant: Card.Outlined

        Item {
            implicitHeight: 72
            implicitWidth: 160
        }
    }
}
