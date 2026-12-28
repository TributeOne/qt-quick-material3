// SPDX-License-Identifier: BSD-3-Clause

// The search view of an IconButton at the lower right corner of the scene: wider than the button,
// and moved into the window (AnchorScene.qml).

import QtQuick
import Material3

AnchorScene {
    iconButton: IconButton {
        icon.name: "search"
    }
}
