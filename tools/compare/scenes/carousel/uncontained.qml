// SPDX-License-Identifier: BSD-3-Clause

// Items of one length that shrink to 60, at rest and 120 on.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel
    scrolled: 120

    CarouselView {
        id: carousel

        anchors.fill: parent
        itemExtent: 150
        shrinkExtent: 60
        model: 6

        delegate: CarouselTile {}
    }
}
