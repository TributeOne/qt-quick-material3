// SPDX-License-Identifier: BSD-3-Clause

// An input chip that takes a tap and is not selected.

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
    }
}
