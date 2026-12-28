// SPDX-License-Identifier: BSD-3-Clause

// The elevated filter chip: enabled, selected and disabled.

import QtQuick

ChipScene {
    id: scene

    checked: scene.sceneState === "selected"
    elevated: true
}
