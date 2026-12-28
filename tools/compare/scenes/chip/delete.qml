// SPDX-License-Identifier: BSD-3-Clause

// A chip that can be deleted, with its delete icon, a cross in a disc.

import QtQuick
import Material3

AnyChipScene {
    chip: albums

    Chip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        text: "Albums"
        deletable: true
    }
}
