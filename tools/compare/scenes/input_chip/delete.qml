// SPDX-License-Identifier: BSD-3-Clause

// An input chip that can be deleted: enabled, selected and disabled, where it
// keeps the icon.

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
        checked: scene.sceneState === "selected"
        deletable: true
    }
}
