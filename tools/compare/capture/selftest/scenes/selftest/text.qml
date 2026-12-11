// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a line of text, and one centered in a taller box.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            label: text(label),
            boxed: text(boxed)
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Text {
        id: label

        font.pixelSize: 20
        text: "Hamburg"
        x: 30
        y: 20
    }

    Text {
        id: boxed

        font.pixelSize: 20
        height: 50
        text: "Hamburg"
        verticalAlignment: Text.AlignVCenter
        x: 30
        y: 60
    }
}
