// SPDX-License-Identifier: BSD-3-Clause

// A background color of its own, a foreground color, and both.

import QtQuick
import Material3

AvatarScene {
    id: scene

    avatars: [background, foreground, both]

    Row {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 16

        CircleAvatar {
            id: background

            anchors.verticalCenter: parent.verticalCenter
            backgroundColor: scene.Theme.colorScheme.tertiaryContainer
            text: "AH"
        }

        CircleAvatar {
            id: foreground

            anchors.verticalCenter: parent.verticalCenter
            foregroundColor: scene.Theme.colorScheme.error
            text: "AH"
        }

        CircleAvatar {
            id: both

            anchors.verticalCenter: parent.verticalCenter
            backgroundColor: scene.Theme.colorScheme.primary
            foregroundColor: scene.Theme.colorScheme.onPrimary

            Icon {
                name: "person"
            }
        }
    }
}
