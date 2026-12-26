// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a series scene that does nothing with its trigger.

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
    }
}
