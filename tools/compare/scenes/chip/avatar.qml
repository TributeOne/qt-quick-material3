// SPDX-License-Identifier: BSD-3-Clause

// A chip that only shows something, with an icon as its avatar.

import QtQuick
import Material3

AnyChipScene {
    chip: albums

    Chip {
        id: albums

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        text: "Albums"

        avatar: Icon {
            name: "album"
        }
    }
}
