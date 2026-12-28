// SPDX-License-Identifier: BSD-3-Clause

// The first item hovered, focused and pressed: the ink lies over what is in it.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel

    CarouselView {
        id: carousel

        anchors.fill: parent
        itemExtent: 150
        model: 6
        // what takes its taps, once it is there
        onCountChanged: scene.target = carousel.buttons.children[0]

        delegate: CarouselTile {}
    }
}
