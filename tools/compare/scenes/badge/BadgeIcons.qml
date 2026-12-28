// SPDX-License-Identifier: BSD-3-Clause

// The scenes icon and mirrored: the small badge, one with a digit and one with a count above
// maxCount, each on an icon, in both layout directions.

import QtQuick
import Material3

BadgeScene {
    id: scene

    property bool mirrored: false

    badges: [small, digit, many]

    Row {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        LayoutMirroring.enabled: scene.mirrored
        LayoutMirroring.childrenInherit: true
        spacing: 32

        Badge {
            id: small

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: digit

            label: "3"

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: many

            count: 1000

            Icon {
                name: "mail"
            }
        }
    }
}
