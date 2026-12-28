// SPDX-License-Identifier: BSD-3-Clause

// A large item between two small ones, at rest and a third of the way to the next.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel
    scrolled: 90

    CarouselView {
        id: carousel

        anchors.fill: parent
        flexWeights: [1, 6, 1]
        initialItem: 1
        model: 6

        delegate: CarouselTile {}
    }
}
