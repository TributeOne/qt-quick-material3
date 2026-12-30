// SPDX-License-Identifier: BSD-3-Clause

// The open menu, with the entry whose label is in the field highlighted. In the state item_hovered the
// program has the mouse pointer on the third, in marked_hovered on the highlighted one.

import QtQuick
import Material3

DropdownScene {
    id: scene

    menu.initialSelection: 1
    pointerTarget: scene.sceneState === "item_hovered" ? scene.entry(2) : scene.sceneState === "marked_hovered" ? scene.entry(1) : null
    shown: 4
    showsInput: true

    Component.onCompleted: scene.menu.open()

    DropdownMenuEntry {
        value: 0
        label: "Blue"
    }

    DropdownMenuEntry {
        value: 1
        label: "Pink"
    }

    DropdownMenuEntry {
        value: 2
        label: "Green"
    }

    DropdownMenuEntry {
        value: 3
        label: "Gray"
        enabled: false
    }
}
