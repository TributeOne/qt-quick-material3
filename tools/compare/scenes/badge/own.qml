// SPDX-License-Identifier: BSD-3-Clause

// Badges with sizes, colors, a text style and a padding of their own, and one without a child.

import QtQuick
import Material3

BadgeScene {
    id: scene

    badges: [dot, large, alone]

    Row {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 32

        Badge {
            id: dot

            backgroundColor: scene.Theme.colorScheme.primary
            smallSize: 12

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: large

            backgroundColor: scene.Theme.colorScheme.tertiaryContainer
            horizontalPadding: 8
            label: "12"
            largeSize: 24
            textColor: scene.Theme.colorScheme.onTertiaryContainer
            textStyle: scene.Theme.textTheme.titleSmall
            verticalPadding: 4

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: alone

            anchors.verticalCenter: parent.verticalCenter
            label: "new"
        }
    }
}
