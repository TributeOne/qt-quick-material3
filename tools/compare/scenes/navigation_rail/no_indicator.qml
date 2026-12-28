// SPDX-License-Identifier: BSD-3-Clause

// A rail without an indicator: the icons alone, and the ink not rounded.

import QtQuick
import Material3

RailScene {
    labelType: NavigationRail.All
    useIndicator: false
    indicatorPart: false
}
