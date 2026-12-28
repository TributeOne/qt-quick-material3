// SPDX-License-Identifier: BSD-3-Clause

// An input chip with an icon as its avatar: not selected (enabled), and
// selected, where the check mark is drawn on a scrim over the avatar.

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
        text: "Albums"
        checked: scene.sceneState === "selected"

        avatar: Icon {
            name: "album"
        }
    }
}
