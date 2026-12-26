// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a series scene whose marker is no color of six digits.

import QtQuick
import Material3Compare

Scene {
    id: scene

    markers: ({
            bar: "steelblue"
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
}
