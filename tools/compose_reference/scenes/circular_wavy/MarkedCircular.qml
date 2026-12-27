// SPDX-License-Identifier: BSD-3-Clause

// The series circular_wavy/* of an indicator with a value: the style's
// CircularWavyProgressIndicator, side by side in a white box of 128 by 64, each 48 by 48, as
// on the original's side (WavyProgressScenes.kt, which says what the parts show and why the
// scenes follow what they follow).
//
// - whole: the left one, whose arc (`arc`) and track (`track`) have marker colors.
// - slit: the right one, in another marker color and covered but for a slit of 1 over one
//   half of its height (shared/ColumnSlit.qml): `phase` is the arc where it crosses that
//   column.
// - slitAt, slitTop: where the slit begins, from the left and from the top: 28 and 0, the
//   upper half near twelve o'clock, unless a scene says otherwise (amplitude_down: 38 and 24,
//   the lower half near half past four, WavyProgressScenes.kt, "The star and the morph").
// - from, to: the progress before the trigger and after it.
// - moves: whether the wave moves from the trigger on. It stands before: waveSpeed is 0 until
//   the trigger, which leaves the wave at an offset of 0 as on the original's side, and the
//   default from then on, the wavelength. With false it stands throughout, as the original's
//   does in a scene whose amplitude falls.
//
// Everything else is the style's default.
//
// Not compared by these scenes: colors, and the shape of the wave, which is seen in one
// column only. Not covered: other strokes, gaps, wavelengths and speeds than the defaults,
// an amplitude that an app gives, an indicator that is not visible, a wave that moves while
// it flattens, and a change between an indicator with a value and one without.

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    property real from: 0.5
    property bool moves: true
    property bool slit: true
    property real slitAt: 28
    property real slitTop: 0
    property real to: 0.5
    property bool whole: true

    markers: {
        const colors = {};
        if (scene.whole) {
            colors.arc = "#FF00FF";
            colors.track = "#FFFF00";
        }
        if (scene.slit)
            colors.phase = "#00FFFF";
        return colors;
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    CircularWavyProgressIndicator {
        id: wholeIndicator

        color: "#FF00FF"
        trackColor: "#FFFF00"
        value: scene.triggered ? scene.to : scene.from
        visible: scene.whole
        waveSpeed: scene.moves && scene.triggered ? wholeIndicator.wavelength : 0
        x: 8
        y: 8
    }

    CircularWavyProgressIndicator {
        id: slitIndicator

        color: "#00FFFF"
        trackColor: "#00FF00"
        value: scene.triggered ? scene.to : scene.from
        visible: scene.slit
        waveSpeed: scene.moves && scene.triggered ? slitIndicator.wavelength : 0
        x: 72
        y: 8

        ColumnSlit {
            at: scene.slitAt
            rows: 24
            from: scene.slitTop
        }
    }
}
