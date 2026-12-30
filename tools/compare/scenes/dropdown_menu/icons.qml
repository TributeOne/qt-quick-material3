// SPDX-License-Identifier: BSD-3-Clause

// A field with an icon and a menu in which one entry has an icon before its label and one behind it:
// closed, where the arrow is no part, and open.

import QtQuick
import Material3

DropdownScene {
    id: scene

    menu.leadingIcon: "search"
    shown: scene.sceneState === "open" ? 3 : 0
    showsArrow: scene.sceneState === "open"

    Component.onCompleted: {
        if (scene.sceneState === "open")
            scene.menu.open();
    }

    DropdownMenuEntry {
        label: "Rename"
        leadingIcon: "edit"
    }

    DropdownMenuEntry {
        label: "Duplicate"
    }

    DropdownMenuEntry {
        label: "Remove"
        trailingIcon: "delete"
    }
}
