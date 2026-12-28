// SPDX-License-Identifier: BSD-3-Clause

// An action chip: a suggestion chip of Material 3.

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
    }
}
