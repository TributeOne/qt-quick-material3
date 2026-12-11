// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a box and a line of text that are half below the scene's bottom
// edge. In the states "gone" and "gone-<ms>" they are below it altogether.

import QtQuick
import Material3Compare

Scene {
    id: scene

    readonly property bool gone: scene.sceneState.startsWith("gone")

    parts: ({
            box: surface(box),
            label: text(label)
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: box

        color: "#336699"
        height: 40
        width: 100
        x: 70
        y: scene.gone ? 130 : 100
    }

    Text {
        id: label

        font.pixelSize: 20
        text: "Hamburg"
        x: 10
        y: scene.gone ? 130 : 110
    }
}
