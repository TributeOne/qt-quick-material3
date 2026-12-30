// SPDX-License-Identifier: BSD-3-Clause

// The closed field that can have the focus and takes no text. The program gives it the focus.

import QtQuick
import Material3

DropdownScene {
    id: scene

    menu.requestFocusOnTap: true
    menu.selectOnly: true
    menu.x: (scene.width - menu.width) / 2
    menu.y: (scene.height - menu.height) / 2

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
