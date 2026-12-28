// SPDX-License-Identifier: BSD-3-Clause

// NavigationRail.None. In the states released- the indicators are on their way and are compared
// by their pixels.

import QtQuick

RailScene {
    labelParts: false
    indicatorPart: !sceneState.startsWith("released-")
}
