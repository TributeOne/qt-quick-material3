// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// LinearWavyProgressIndicator with the defaults of WavyProgressIndicatorDefaults
// (commonMain/androidx/compose/material3/WavyProgressIndicator.kt), its tokens
// (commonMain/androidx/compose/material3/tokens/LinearProgressIndicatorTokens.kt,
// commonMain/androidx/compose/material3/tokens/ProgressIndicatorTokens.kt), all Copyright
// 2024 The Android Open Source Project, and what it draws
// (commonMain/androidx/compose/material3/internal/LinearWavyProgressModifiers.kt, Copyright
// 2025 The Android Open Source Project). Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: WP is compose material3: WavyProgressIndicator.kt, LT compose
// material3: tokens/LinearProgressIndicatorTokens.kt, PT compose material3:
// tokens/ProgressIndicatorTokens.kt, LW compose material3:
// internal/LinearWavyProgressModifiers.kt.

import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T
import Material3

// The linear progress indicator of Material 3 Expressive, whose line is a wave: it shows how
// far something has come, or, indeterminate, that something is going on. From Compose
// Material 3 (docs/decisions/0032): the original has no wavy indicator. The value, its range
// and indeterminate are those of Qt's ProgressBar.
//
//     LinearWavyProgressIndicator {
//         value: 0.4
//     }
//
// With a value the line is a wave between a tenth and 95 percent of the way and flat at and
// outside them (amplitude), the track begins after a gap, and a dot marks the end of the
// track, the stop indicator. Indeterminate, two wavy lines run over the track one after the
// other, in a cycle of 1750 ms. The wave moves by a wavelength a second (waveSpeed).
//
// The indicator is 240 by 10 unless it is given a size, and is the same in both levels of
// the style. Its motion has durations and curves and no spring, whatever the motion scheme.
// It moves only while it is visible, and while there is something that moves: indeterminate,
// while the amplitude is on its way, and while the wave is drawn.
//
// For assistive technology the indicator is a progress bar with its value; indeterminate,
// it is an indicator without a value. It takes no input and no focus.
//
// Not ported: the cap, the join and the path effect of the origin's two Stroke arguments.
// Both strokes have round caps, the origin's defaults (WP:408-453). And the room of 10 above
// and below the indicator that the origin adds for a screen reader (WP:114, 214).
T.ProgressBar {
    id: control

    // The color of the line and of the stop indicator: primary (WP:400-401, PT:22-23; LW:545)
    property color color: control.Theme.colorScheme.primary

    // The color of the track: secondaryContainer (WP:404-405, PT:34-35)
    property color trackColor: control.Theme.colorScheme.secondaryContainer

    // How thick the line is, the width of the origin's stroke (WP:408-417, LT:24-25)
    property real strokeWidth: 4

    // The same of the track, of its trackStroke (WP:432-441, LT:48-49)
    property real trackStrokeWidth: 4

    // The room between the line and the track (WP:481, LT:45-46)
    property real gapSize: 4

    // The greatest size of the stop indicator, which is never thicker than the track
    // (WP:469, LT:39-40; LW:737). Only an indicator with a value has one.
    property real stopSize: 4

    // How much of the wave the line has, from 0, a flat line, to 1. With a value the
    // origin's argument is a function of the progress, and so is this binding unless an app
    // gives another one: 1 between a tenth and 95 percent of the way, else 0 (WP:107,
    // 490-497). Indeterminate it is 1 (WP:177). A change takes 500 ms.
    property real amplitude: control.indeterminate ? 1 : motion.defaultAmplitude(control.position)

    // The length of a wave: 40 with a value, 20 indeterminate (WP:456-460, LT:30-31, 36-37)
    property real wavelength: control.indeterminate ? 20 : 40

    // How far the wave moves in a second: one wavelength (WP:109, 179). 0 for a wave that
    // stands.
    property real waveSpeed: control.wavelength

    // For measuring and tests: the box in which the track and the line are drawn, the whole
    // indicator; and the stop indicator, null while there is none.
    readonly property Item indicatorItem: picture
    readonly property Item stopIndicatorItem: stop.visible ? stop : null

    // WP:463-466, LT:51-52
    implicitWidth: 240
    implicitHeight: 10

    // WP:125, 220
    clip: true

    // The origin tells a progress bar with its value, and one without a value when it is
    // indeterminate (WP:115-120, 215). Qt gives its ProgressBar the role ProgressBar, which
    // carries a value, in both cases; Indicator is a role without one, as in
    // LinearProgressIndicator.qml.
    Accessible.role: control.indeterminate ? Accessible.Indicator : Accessible.ProgressBar

    // What is drawn, turned by half a turn in a right-to-left layout (LW:522, 703)
    Item {
        id: picture

        anchors.fill: parent
        rotation: control.mirrored ? 180 : 0

        Shape {
            anchors.fill: parent
            // The renderer that draws curves as curves, with antialiased edges
            preferredRendererType: Shape.CurveRenderer

            // The track, in the pieces that the lines leave (LW:523-528, 704-709)
            ShapePath {
                fillColor: "transparent"
                strokeColor: control.trackColor
                strokeWidth: control.trackStrokeWidth
                capStyle: ShapePath.RoundCap

                PathSvg {
                    path: motion.trackPath
                }
            }

            // The line, or the two lines of an indeterminate indicator (LW:530-536, 711-717)
            ShapePath {
                fillColor: "transparent"
                strokeColor: control.color
                strokeWidth: control.strokeWidth
                capStyle: ShapePath.RoundCap

                PathSvg {
                    path: motion.progressPath
                }
            }
        }

        // The stop indicator, a circle since the track has round caps (LW:755-764)
        Rectangle {
            id: stop

            x: motion.stopIndicatorX
            y: (picture.height - height) / 2
            width: motion.stopIndicatorSize
            height: motion.stopIndicatorSize
            radius: height / 2
            visible: motion.stopIndicatorSize > 0
            color: control.color
        }
    }

    LinearWavyProgressMotion {
        id: motion

        indeterminate: control.indeterminate
        // (value - from) / (to - from), within 0..1: the origin's progress, coerced (LW:482)
        position: control.position
        amplitude: control.amplitude
        wavelength: control.wavelength
        waveSpeed: control.waveSpeed
        strokeWidth: control.strokeWidth
        trackStrokeWidth: control.trackStrokeWidth
        gapSize: control.gapSize
        stopSize: control.stopSize
        width: control.width
        height: control.height
        seen: control.visible
    }

    // The clock of the wave, of the amplitude and of the indeterminate lines: an animation of
    // the scene, so that it runs with the frames and with whatever drives the scene's
    // animations. It only has to go on: the indicator counts its own time from it
    // (wavyprogressmotion.h).
    NumberAnimation {
        target: motion
        property: "clock"
        from: 0
        to: motion.cycle
        duration: motion.cycle
        loops: Animation.Infinite
        running: motion.moving && control.visible
    }
}
