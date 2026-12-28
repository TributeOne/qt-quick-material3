// SPDX-License-Identifier: BSD-3-Clause

// An action chip with an icon as its avatar, an assist chip of Material 3:
// enabled and disabled.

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

        avatar: Icon {
            name: "album"
        }
    }
}
