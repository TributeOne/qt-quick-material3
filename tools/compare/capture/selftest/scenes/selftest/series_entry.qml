// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a series scene with motion before its trigger. The bar comes in
// to 100 in 300 ms from the scene's creation on; the trigger moves it down
// by 100 in 300 ms.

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
        running: true
        target: bar
        to: 100
    }

    NumberAnimation {
        duration: 300
        from: 0
        property: "y"
        running: scene.triggered
        target: bar
        to: 100
    }
}
