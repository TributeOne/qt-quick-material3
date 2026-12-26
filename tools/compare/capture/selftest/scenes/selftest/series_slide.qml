// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a series. The trigger moves the bar to the right in 300 ms,
// linearly.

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
        id: bar

        color: scene.markers.bar
        height: 20
        width: 20
    }

    NumberAnimation {
        duration: 300
        from: 0
        property: "x"
        running: scene.triggered
        target: bar
        to: 200
    }
}
