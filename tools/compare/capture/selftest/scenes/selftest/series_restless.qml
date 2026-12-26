// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a series scene that is not at rest when its first picture is
// due. The bar comes in for 5000 ms from the scene's creation on.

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
        y: scene.triggered ? 20 : 0
    }

    NumberAnimation {
        duration: 5000
        from: 0
        property: "x"
        running: true
        target: bar
        to: 200
    }
}
