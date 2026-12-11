// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a target that cannot get active focus, because it is disabled.

import QtQuick
import Material3Compare

Scene {
    id: scene

    target: pad

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: pad

        anchors.centerIn: parent
        color: "#cccccc"
        enabled: false
        height: 40
        width: 100
    }
}
