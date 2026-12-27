// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// CircularWavyProgressIndicator with the defaults of WavyProgressIndicatorDefaults
// (commonMain/androidx/compose/material3/WavyProgressIndicator.kt), its tokens
// (commonMain/androidx/compose/material3/tokens/CircularProgressIndicatorTokens.kt,
// commonMain/androidx/compose/material3/tokens/ProgressIndicatorTokens.kt), all Copyright
// 2024 The Android Open Source Project, and what it draws
// (commonMain/androidx/compose/material3/internal/CircularWavyProgressModifiers.kt,
// Copyright 2025 The Android Open Source Project). Used under the Apache License, Version
// 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).
//
// Short references: WP is compose material3: WavyProgressIndicator.kt, CT compose
// material3: tokens/CircularProgressIndicatorTokens.kt, PT compose material3:
// tokens/ProgressIndicatorTokens.kt, CW compose material3:
// internal/CircularWavyProgressModifiers.kt.

import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T
import Material3

// The circular progress indicator of Material 3 Expressive, whose arc is a wave: it shows
// how far something has come, or, indeterminate, an arc that grows, shrinks and turns to
// show that something is going on. From Compose Material 3 (docs/decisions/0032): the
// original has no wavy indicator. The value, its range and indeterminate are those of Qt's
// ProgressBar.
//
//     CircularWavyProgressIndicator {
//         indeterminate: true
//     }
//
// With a value the arc begins at twelve o'clock and goes clockwise. It is a wave between a
// tenth and 95 percent of the way and a part of a circle at and outside them (amplitude);
// the track is the rest of the circle, after a gap at each end of the arc. Indeterminate,
// the arc is between a tenth and 87 percent of the circle long, in a cycle of 6000 ms in
// which it turns three times and a quarter turn more every 1500 ms. The wave moves round
// the circle by a wavelength a second (waveSpeed).
//
// The wave is a star with rounded corners that has as many tips as wavelengths fit round
// the circle, at least five: nine with the defaults.
//
// The indicator is 48 by 48 unless it is given a size, and is the same in both levels of
// the style. Its motion has durations and curves and no spring, whatever the motion scheme.
// It moves only while it is visible, and while there is something that moves: indeterminate,
// while the amplitude is on its way, and while the wave is drawn.
//
// For assistive technology the indicator is a progress bar with its value; indeterminate,
// it is an indicator without a value. It takes no input and no focus.
//
// Not ported: the cap, the join and the path effect of the origin's two Stroke arguments.
// Both strokes have round caps, the origin's defaults (WP:420-453).
T.ProgressBar {
    id: control

    // The color of the arc: primary (WP:400-401, PT:22-23)
    property color color: control.Theme.colorScheme.primary

    // The color of the track: secondaryContainer (WP:404-405, PT:34-35)
    property color trackColor: control.Theme.colorScheme.secondaryContainer

    // How thick the arc is, the width of the origin's stroke (WP:420-429, CT:24-25)
    property real strokeWidth: 4

    // The same of the track, of its trackStroke (WP:444-453, CT:39-40)
    property real trackStrokeWidth: 4

    // The room between the arc and the track (WP:487, CT:36-37)
    property real gapSize: 4

    // How much of the wave the arc has, from 0, a part of a circle, to 1. With a value the
    // origin's argument is a function of the progress, and so is this binding unless an app
    // gives another one: 1 between a tenth and 95 percent of the way, else 0 (WP:289,
    // 490-497), and a change takes 500 ms. Indeterminate it is 1 (WP:360), and a change is
    // there at once.
    property real amplitude: control.indeterminate ? 1 : motion.defaultAmplitude(control.position)

    // The length of a wave, to which the number of waves round the circle is rounded
    // (WP:475, CT:30-31)
    property real wavelength: 15

    // How far the wave moves round the circle in a second: one wavelength (WP:291, 362). 0
    // for a wave that stands.
    property real waveSpeed: control.wavelength

    // For measuring and tests: the box in which the track and the arc are drawn, the whole
    // indicator, turned as the picture of an indeterminate indicator is
    readonly property Item indicatorItem: shape

    // WP:472, CT:42-43
    implicitWidth: 48
    implicitHeight: 48

    // As in LinearWavyProgressIndicator.qml (WP:308-317, 368)
    Accessible.role: control.indeterminate ? Accessible.Indicator : Accessible.ProgressBar

    Shape {
        id: shape

        anchors.fill: parent
        // an indeterminate indicator is turned around its middle (CW:853-859)
        rotation: motion.rotation
        // The renderer that draws curves as curves, with antialiased edges
        preferredRendererType: Shape.CurveRenderer

        // The track (CW:882-885)
        ShapePath {
            fillColor: "transparent"
            strokeColor: control.trackColor
            strokeWidth: control.trackStrokeWidth
            capStyle: ShapePath.RoundCap

            PathSvg {
                path: motion.trackPath
            }
        }

        // The arc (CW:887-890)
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

    CircularWavyProgressMotion {
        id: motion

        indeterminate: control.indeterminate
        // (value - from) / (to - from), within 0..1: the origin's progress, coerced (CW:564)
        position: control.position
        amplitude: control.amplitude
        wavelength: control.wavelength
        waveSpeed: control.waveSpeed
        strokeWidth: control.strokeWidth
        trackStrokeWidth: control.trackStrokeWidth
        gapSize: control.gapSize
        width: control.width
        height: control.height
        seen: control.visible
    }

    // The clock of the wave, of the amplitude and of the indeterminate arc: an animation of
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
