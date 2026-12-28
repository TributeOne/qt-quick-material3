// SPDX-License-Identifier: BSD-3-Clause

// An avatar as the leading item of a list tile.

import QtQuick
import Material3
import Material3Compare

AvatarScene {
    id: scene

    avatars: [avatar]
    parts: Object.assign(scene.partsOf(scene.avatars), {
        title: text(tile.titleItem)
    })

    ListTile {
        id: tile

        anchors.verticalCenter: parent.verticalCenter
        title: "Ada"
        width: parent.width

        leading: CircleAvatar {
            id: avatar

            text: "A"
        }
    }
}
