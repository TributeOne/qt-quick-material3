// SPDX-License-Identifier: BSD-3-Clause

// The circle of a RefreshIndicator while the app loads, 300 and 900 ms after it has begun to turn
// from where the pull has left it. The part is the circle's surface.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            circle: surface(circle.background)
        })

    Component.onCompleted: circle.indeterminate = true

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    RefreshProgressIndicator {
        id: circle

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        value: 0.5
    }
}
