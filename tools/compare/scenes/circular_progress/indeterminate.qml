// SPDX-License-Identifier: BSD-3-Clause

// An indeterminate circular progress indicator, centered, at four time
// points of its first arc cycle; the time counts from the scene's creation.
// The part indicator is the bounding square of the full circle with its
// stroke, whatever part of the circle is painted. No track is painted, so
// there is no such part.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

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
        indeterminate: true
    }
}
