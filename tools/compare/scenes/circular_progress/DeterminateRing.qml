// SPDX-License-Identifier: BSD-3-Clause

// The scenes circular_progress/determinate_*: a circular progress indicator
// at one value, centered. The part indicator is the bounding square of the
// full circle with its stroke, whatever part of the circle is painted. No
// track is painted, so there is no such part.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    required property real value

    parts: ({
            indicator: surface(ring.indicatorItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    CircularProgressIndicator {
        id: ring

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        value: scene.value
    }
}
