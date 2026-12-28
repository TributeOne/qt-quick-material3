// SPDX-License-Identifier: BSD-3-Clause

// Items with a shadow, at rest and on by more than two: each falls on the item before.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel
    scrolled: 330

    CarouselView {
        id: carousel

        anchors.fill: parent
        itemExtent: 150
        elevation: 6
        model: 6

        delegate: CarouselTile {}
    }
}
