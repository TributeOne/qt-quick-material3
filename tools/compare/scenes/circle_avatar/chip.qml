// SPDX-License-Identifier: BSD-3-Clause

// An avatar as the avatar of a filter chip, as large as the slot it has there.

import QtQuick
import Material3
import Material3Compare

AvatarScene {
    id: scene

    avatars: [avatar]
    parts: Object.assign(scene.partsOf(scene.avatars), {
        chip: surface(chip.background),
        label: text(chip.labelItem)
    })

    FilterChip {
        id: chip

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        text: "Ada"

        avatar: CircleAvatar {
            id: avatar

            height: width
            text: "A"
            width: parent?.width ?? 0
        }
    }
}
