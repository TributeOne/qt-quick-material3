// SPDX-License-Identifier: BSD-3-Clause

// An input chip that is selected, with its check mark.

import QtQuick
import Material3
import "../chip"

AnyChipScene {
    id: scene

    chip: albums

    InputChip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        text: "Albums"
        checked: true
    }
}
