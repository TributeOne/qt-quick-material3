// SPDX-License-Identifier: BSD-3-Clause

// The series linear_wavy/* of an indicator with a value: the style's
// LinearWavyProgressIndicator, one below the other in a white box of 240 by 40, each 240 by
// 10, as on the original's side (WavyProgressScenes.kt, which says what the parts show and
// why the scenes follow what they follow).
//
// - whole: the upper one, whose line (`line`) and track (`track`) have marker colors. It has
//   no stop indicator (stopSize 0), which has the line's color and would be a part of the
//   line's box.
// - lower: what the lower one is covered for: "phase", a slit of 1 that begins 5 from the
//   left (shared/ColumnSlit.qml), in which the wave is seen at one place, on its slope when
//   it stands, so that the course tells which way it runs; "end", a slit of 1
//   at the end (shared/CornerSlit.qml), in which the stop indicator and then the line's end
//   are seen; "" for none. Its line has the marker color of that part.
// - from, to: the progress before the trigger and where it goes.
// - evenMs: the progress goes there evenly in this time, at once when it is 0.
// - lateMs: the progress goes there at once, this time after the trigger.
// - moves: whether the wave moves from the trigger on. It stands before: waveSpeed is 0 until
//   the trigger, which leaves the wave at an offset of 0 as on the original's side, and the
//   default from then on, the wavelength.
//
// The two times run as animations of the scene, on the clock of the indicator's own.
// Everything else is the style's default.
//
// Not compared by these scenes: colors, and the shape of the wave between its crests, which
// is seen in one column only; how fine the slit is, is in README.md of the tool, "Limits",
// "What the slit of a wave tells". Not covered: a right-to-left layout, other strokes, gaps,
// wavelengths and speeds than the defaults, an amplitude that an app gives, an indicator that
// is not visible, and a change between an indicator with a value and one without.

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    property int evenMs: 0
    property real from: 0.5
    property int lateMs: 0
    property string lower: "phase"
    property bool moves: true
    readonly property real progress: {
        if (scene.evenMs > 0 || scene.lateMs > 0)
            return scene.stepped;
        return scene.triggered ? scene.to : scene.from;
    }
    // Where the progress is on a course that takes time
    property real stepped: scene.from
    property real to: 0.5
    property bool whole: true

    markers: {
        const colors = {};
        if (scene.whole) {
            colors.line = "#FF00FF";
            colors.track = "#FFFF00";
        }
        if (scene.lower !== "")
            colors[scene.lower] = "#00FFFF";
        return colors;
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    LinearWavyProgressIndicator {
        id: upperIndicator

        color: "#FF00FF"
        stopSize: 0
        trackColor: "#FFFF00"
        value: scene.progress
        visible: scene.whole
        waveSpeed: scene.moves && scene.triggered ? upperIndicator.wavelength : 0
        y: 5
    }

    LinearWavyProgressIndicator {
        id: lowerIndicator

        color: "#00FFFF"
        trackColor: "#00FF00"
        value: scene.progress
        visible: scene.lower !== ""
        waveSpeed: scene.moves && scene.triggered ? lowerIndicator.wavelength : 0
        y: 25

        ColumnSlit {
            at: 5
            visible: scene.lower === "phase"
        }

        CornerSlit {
            visible: scene.lower === "end"
        }
    }

    SequentialAnimation {
        running: scene.triggered && scene.lateMs > 0

        PauseAnimation {
            duration: scene.lateMs
        }

        PropertyAction {
            property: "stepped"
            target: scene
            value: scene.to
        }
    }

    NumberAnimation {
        duration: scene.evenMs
        from: scene.from
        property: "stepped"
        running: scene.triggered && scene.evenMs > 0
        target: scene
        to: scene.to
    }
}
