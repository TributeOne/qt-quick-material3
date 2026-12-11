// SPDX-License-Identifier: BSD-3-Clause

// An indeterminate linear progress indicator of 200 wide, centered, at four
// time points of its first cycle; the time counts from the scene's creation.
// The part track is the whole bar, the indicator's background. Two lines
// move over it, one after the other: indicator is the first, indicator_2 the
// second. A line that is not painted at a time point is not a part of that
// state: the first two time points list the first line, the last two the
// second.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property bool secondLine: scene.sceneState === "indeterminate-1200" || scene.sceneState === "indeterminate-1500"

    parts: scene.secondLine ? ({
            track: surface(bar.background),
            indicator_2: surface(bar.indicator2Item)
        }) : ({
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
        indeterminate: true
        width: 200
    }
}
