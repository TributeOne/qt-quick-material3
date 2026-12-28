// SPDX-License-Identifier: BSD-3-Clause

// Three lengths in a mirrored layout, at rest and 75 on.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel
    scrolled: 75

    CarouselView {
        id: carousel

        anchors.fill: parent
        LayoutMirroring.enabled: true
        LayoutMirroring.childrenInherit: true
        flexWeights: [3, 2, 1]
        model: 6

        delegate: CarouselTile {}
    }
}
