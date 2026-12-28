// SPDX-License-Identifier: BSD-3-Clause

// The elevated action chip.

import QtQuick
import Material3
import "../chip"

AnyChipScene {
    id: scene

    chip: albums

    ActionChip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        text: "Albums"
        elevated: true
    }
}
