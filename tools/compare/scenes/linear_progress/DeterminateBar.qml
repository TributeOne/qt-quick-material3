// SPDX-License-Identifier: BSD-3-Clause

// The scenes linear_progress/determinate_*: a linear progress indicator of
// 200 wide at one value, centered. The part track is the whole bar, the
// indicator's background; indicator is the bar from the start to the value.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    required property real value

    parts: ({
            track: surface(bar.background),
            indicator: surface(bar.indicatorItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    LinearProgressIndicator {
        id: bar

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        value: scene.value
        width: 200
    }
}
