// SPDX-License-Identifier: BSD-3-Clause

// A background image below the text, a foreground image over both, a background image in a box
// that is wider than high, and a high image in a larger circle.

import QtQuick
import Material3

AvatarScene {
    id: scene

    avatars: [below, above, wideBox, large]

    Row {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 16

        CircleAvatar {
            id: below

            anchors.verticalCenter: parent.verticalCenter
            backgroundImage: scene.wide
            foregroundColor: "#ffffff"
            text: "AH"
        }

        CircleAvatar {
            id: above

            anchors.verticalCenter: parent.verticalCenter
            backgroundImage: scene.wide
            foregroundImage: scene.high
            text: "AH"
        }

        CircleAvatar {
            id: wideBox

            anchors.verticalCenter: parent.verticalCenter
            backgroundImage: scene.wide
            height: 40
            width: 60
        }

        CircleAvatar {
            id: large

            anchors.verticalCenter: parent.verticalCenter
            foregroundImage: scene.high
            radius: 24
        }
    }
}
