// SPDX-License-Identifier: BSD-3-Clause

// A filter chip that can be deleted, with the pointer and the focus on its
// delete button: hovered, where the chip around it is hovered too, focused,
// where the chip shows the focus too, and pressed, where the button shows the
// press 100 ms after it began and the chip none. Without the button's tooltip,
// as in the reference.

import QtQuick

ChipScene {
    id: scene

    deletable: true
    deleteButtonTooltipMessage: ""
    target: scene.deleteButtonItem
}
