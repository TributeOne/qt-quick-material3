// SPDX-License-Identifier: BSD-3-Clause

// The elevated choice chip that is selected.

import QtQuick
import Material3
import "../chip"

AnyChipScene {
    id: scene

    chip: albums

    ChoiceChip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        text: "Albums"
        checked: true
        elevated: true
    }
}
