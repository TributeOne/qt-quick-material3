// SPDX-License-Identifier: BSD-3-Clause

// The series circular_wavy/indeterminate: the style's indeterminate
// CircularWavyProgressIndicator in a white box of 128 by 64, as on the original's side
// (WavyProgressScenes.kt), its arc in a marker color (`arc`, the box around the arc, which
// turns). It becomes visible with the trigger, so its cycle of 6000 ms and its wave begin
// there: an indicator that is not visible does not move. Before, the box is empty.
//
// Not compared: colors, the track, the wave's motion round the arc. Not covered: an amplitude
// or a speed that an app gives, and more than the first 2328 ms: the cycle's second half, in
// which the arc shrinks, and its third and fourth quarter turns.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    markers: ({
            arc: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    CircularWavyProgressIndicator {
        color: "#FF00FF"
        indeterminate: true
        trackColor: "#00FF00"
        visible: scene.triggered
        x: 8
        y: 8
    }
}
