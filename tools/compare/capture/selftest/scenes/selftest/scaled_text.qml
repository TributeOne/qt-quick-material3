// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a line of text, and the same line scaled to 0.75 around its top
// left corner.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            plain: text(plain),
            scaled: text(scaled)
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Text {
        id: plain

        font.pixelSize: 20
        text: "Hamburg"
        x: 30
        y: 20
    }

    Text {
        id: scaled

        font.pixelSize: 20
        scale: 0.75
        text: "Hamburg"
        transformOrigin: Item.TopLeft
        x: 30
        y: 60
    }
}
