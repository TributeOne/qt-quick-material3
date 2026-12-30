// SPDX-License-Identifier: BSD-3-Clause

// The open menu of the scene icons, right to left.

import QtQuick
import Material3

DropdownScene {
    id: scene

    menu.leadingIcon: "search"
    menu.x: scene.width - menu.width - 16
    menu.LayoutMirroring.enabled: true
    shown: 3

    Component.onCompleted: scene.menu.open()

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
