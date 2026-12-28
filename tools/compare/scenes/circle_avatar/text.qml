// SPDX-License-Identifier: BSD-3-Clause

// The initials, an icon, a larger avatar and one that is less high than its line.

import QtQuick
import Material3

AvatarScene {
    id: scene

    avatars: [initials, person, large, small]

    Row {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 16

        CircleAvatar {
            id: initials

            anchors.verticalCenter: parent.verticalCenter
            text: "AH"
        }

        CircleAvatar {
            id: person

            anchors.verticalCenter: parent.verticalCenter

            Icon {
                name: "person"
            }
        }

        CircleAvatar {
            id: large

            anchors.verticalCenter: parent.verticalCenter
            radius: 28
            text: "B"
        }

        CircleAvatar {
            id: small

            anchors.verticalCenter: parent.verticalCenter
            radius: 10
            text: "C"
        }
    }
}
