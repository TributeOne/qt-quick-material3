// SPDX-License-Identifier: BSD-3-Clause

// The bar with the labels shown, 360 x 160 with room above it for the tooltip of the hovered
// destination; the states on the last destination, which is not chosen. In the states
// released- the indicators are on their way and are compared by their pixels.

import QtQuick

NavigationScene {
    indicatorPart: !sceneState.startsWith("released-")
}
