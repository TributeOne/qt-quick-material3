// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a scene that takes the focus away from the capture window with
// a window of its own.

import QtQuick
import Material3Compare

Scene {
    id: scene

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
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
