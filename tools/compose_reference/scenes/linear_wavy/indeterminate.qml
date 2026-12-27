// SPDX-License-Identifier: BSD-3-Clause

// The series linear_wavy/indeterminate: the style's indeterminate LinearWavyProgressIndicator
// twice in a white box of 240 by 40, as on the original's side (WavyProgressScenes.kt): with
// its two lines in one marker color (`line`, the box around both), and covered but for a
// slit of 1 in its middle (`passing`, there while a line lies across it). Both become visible
// with the trigger, so their cycle of 1750 ms and their wave begin there: an indicator that
// is not visible does not move. Before, the box is empty.
//
// Not compared: colors, the track and its pieces between the lines, the amplitude. Not
// covered: an amplitude or a speed that an app gives, and more than the first 2328 ms.

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    markers: ({
            line: "#FF00FF",
            passing: "#00FFFF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    LinearWavyProgressIndicator {
        color: "#FF00FF"
        indeterminate: true
        trackColor: "#00FF00"
        visible: scene.triggered
        y: 5
    }

    LinearWavyProgressIndicator {
        color: "#00FFFF"
        indeterminate: true
        trackColor: "#00FF00"
        visible: scene.triggered
        y: 25

        ColumnSlit {
            at: 120
        }
    }
}
