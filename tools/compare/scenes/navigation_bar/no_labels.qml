// SPDX-License-Identifier: BSD-3-Clause

// NavigationBar.AlwaysHide: the icons in the middle of the bar, no label is a part.

import QtQuick
import Material3

NavigationScene {
    labelBehavior: NavigationBar.AlwaysHide
    labelParts: false
}
