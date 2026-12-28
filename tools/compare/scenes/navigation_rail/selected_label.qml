// SPDX-License-Identifier: BSD-3-Clause

// NavigationRail.Selected: the chosen label shown, the others not; the tap on the last
// destination moves the labels (released-). The indicator is a part at rest.

import QtQuick
import Material3

RailScene {
    labelType: NavigationRail.Selected
    indicatorPart: sceneState === "enabled"
}
