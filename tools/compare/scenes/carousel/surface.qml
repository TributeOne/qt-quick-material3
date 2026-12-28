// SPDX-License-Identifier: BSD-3-Clause

// A color, an elevation, a radius and a padding of its own, below items without a ground.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel

    CarouselView {
        id: carousel

        anchors.fill: parent
        itemExtent: 150
        backgroundColor: scene.Theme.colorScheme.surfaceContainerHigh
        elevation: 3
        padding: 12
        radius: 12
        model: 6

        delegate: CarouselTile {
            filled: false
        }
    }
}
