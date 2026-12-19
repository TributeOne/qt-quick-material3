// SPDX-License-Identifier: BSD-3-Clause

// NavigationBar.OnlyShowSelected: the chosen label shown, the others not; the tap on the last
// destination moves the labels and the icons (released-). The indicator is a part at rest.

import QtQuick
import Material3

NavigationScene {
    labelBehavior: NavigationBar.OnlyShowSelected
    indicatorPart: sceneState === "enabled"
}
