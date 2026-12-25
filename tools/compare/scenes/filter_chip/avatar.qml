// SPDX-License-Identifier: BSD-3-Clause

// A filter chip with an icon as its avatar: not selected (enabled), and
// selected, where the check mark is drawn on a scrim over the avatar.

import QtQuick
import Material3

ChipScene {
    id: scene

    checked: scene.sceneState === "selected"

    avatar: Icon {
        name: "album"
    }
}
