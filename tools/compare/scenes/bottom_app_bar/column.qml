// SPDX-License-Identifier: BSD-3-Clause

// A bottom app bar with an icon above a line of text in its middle, over the whole scene,
// 360 x 80. The part container is the bar's background, icon_0 the square of the icon,
// label the line of the text, which has the font the bar hands on.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(bar.background),
            icon_0: icon(symbol),
            label: text(label)
        })

    BottomAppBar {
        id: bar

        anchors.bottom: parent.bottom
        width: parent.width

        Column {
            anchors.centerIn: parent
            // the original centers to fractions of a pixel
            anchors.alignWhenCentered: false

            Icon {
                id: symbol

                anchors.horizontalCenter: parent.horizontalCenter
                anchors.alignWhenCentered: false
                name: "queue_music"
            }

            Label {
                id: label

                text: "Queue"
            }
        }
    }
}
