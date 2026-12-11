// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a scene that loads, but with a QML warning.

import QtQuick
import Material3Compare

Scene {
    id: scene

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
        opacity: nothing.opacity
    }
}
