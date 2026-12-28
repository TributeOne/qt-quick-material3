// SPDX-License-Identifier: BSD-3-Clause

// A chip that can be deleted, with the pointer and the focus on its delete
// button: the chip around it shows none of the states, and the press is shown
// from its beginning on. Without the button's tooltip, as in the reference.

import QtQuick
import Material3

AnyChipScene {
    chip: albums
    target: albums.deleteButtonItem

    Chip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        text: "Albums"
        deletable: true
        deleteButtonTooltipMessage: ""
    }
}
