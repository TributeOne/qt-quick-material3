// SPDX-License-Identifier: BSD-3-Clause

// Badges at other alignments and with an offset of their own.

import QtQuick
import Material3

BadgeScene {
    badges: [topStart, bottomCenter, bottomEnd, middle, moved]

    Row {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 32

        Badge {
            id: topStart

            alignment: Qt.AlignTop | Qt.AlignLeft

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: bottomCenter

            alignment: Qt.AlignBottom | Qt.AlignHCenter

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: bottomEnd

            alignment: Qt.AlignBottom | Qt.AlignRight
            label: "12"

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: middle

            alignment: Qt.AlignCenter
            label: "3"

            Icon {
                name: "mail"
            }
        }

        Badge {
            id: moved

            label: "3"
            offset: Qt.point(10, -8)

            Icon {
                name: "mail"
            }
        }
    }
}
