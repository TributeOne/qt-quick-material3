// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a series scene that takes the focus away from the capture
// window with a window of its own.

import QtQuick
import Material3Compare

Scene {
    id: scene

    markers: ({
            bar: "#336699"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        color: scene.markers.bar
        height: 20
        width: 20
        y: scene.triggered ? 20 : 0
    }

    Timer {
        interval: 100
        running: true

        onTriggered: thief.requestActivate()
    }

    Window {
        id: thief

        height: 20
        visible: true
        width: 20
    }
}
