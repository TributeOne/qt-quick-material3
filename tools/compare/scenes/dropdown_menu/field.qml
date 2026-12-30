// SPDX-License-Identifier: BSD-3-Clause

// The closed field in the middle of the scene, as wide as it asks for. States: focused is driven by
// the program on the field, disabled and error are set.

import QtQuick
import Material3

DropdownScene {
    id: scene

    menu.enabled: scene.sceneState !== "disabled"
    menu.errorText: scene.sceneState === "error" ? "Error text" : ""
    menu.requestFocusOnTap: true
    menu.x: (scene.width - menu.width) / 2
    menu.y: (scene.height - menu.height) / 2
    showsCursor: scene.sceneState === "focused"

    DropdownMenuEntry {
        label: "Blue"
    }

    DropdownMenuEntry {
        label: "Pink"
    }

    DropdownMenuEntry {
        label: "Green"
    }

    DropdownMenuEntry {
        label: "Gray"
        enabled: false
    }
}
