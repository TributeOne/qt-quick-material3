// SPDX-License-Identifier: BSD-3-Clause

// A field with a width of its own, which the first label is too long for: it wraps.

import QtQuick
import Material3

DropdownScene {
    id: scene

    menu.width: 160
    shown: 2

    Component.onCompleted: scene.menu.open()

    DropdownMenuEntry {
        label: "A label too long for the field"
    }

    DropdownMenuEntry {
        label: "Short"
    }
}
