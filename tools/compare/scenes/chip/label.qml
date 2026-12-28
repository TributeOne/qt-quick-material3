// SPDX-License-Identifier: BSD-3-Clause

// A chip that only shows something.

import QtQuick
import Material3

AnyChipScene {
    chip: albums

    Chip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        text: "Albums"
    }
}
