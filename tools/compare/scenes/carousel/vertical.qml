// SPDX-License-Identifier: BSD-3-Clause

// From above, at rest and 45 on.

import QtQuick
import Material3

CarouselScene {
    id: scene

    carousel: carousel
    scrolled: 45

    CarouselView {
        id: carousel

        anchors.fill: parent
        orientation: Qt.Vertical
        flexWeights: [1, 2, 1]
        model: 6

        delegate: CarouselTile {}
    }
}
