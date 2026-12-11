// SPDX-License-Identifier: BSD-3-Clause

// Self-test: one rectangle at a known place.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            box: surface(box)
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
        y: 40
    }
}
