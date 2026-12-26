// SPDX-License-Identifier: BSD-3-Clause

// Self-test, with the style only: what a series scene finds in the theme. The
// bar is 40 wide under Material 3 Expressive and 20 otherwise, and at 100
// with the standard motion scheme and at 0 with the expressive one. The
// trigger moves it down.

import QtQuick
import Material3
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
        width: scene.Theme.styleVariant === Theme.Material3Expressive ? 40 : 20
        x: scene.Theme.motionScheme === Theme.StandardMotion ? 100 : 0
        y: scene.triggered ? 20 : 0
    }
}
