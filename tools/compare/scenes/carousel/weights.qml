// SPDX-License-Identifier: BSD-3-Clause

// Three lengths, the carousel ending where the last item is seen in full; at rest and 75 on.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel
    scrolled: 75

    CarouselView {
        id: carousel

        anchors.fill: parent
        flexWeights: [3, 2, 1]
        consumeMaxWeight: false
        model: 6

        delegate: CarouselTile {}
    }
}
