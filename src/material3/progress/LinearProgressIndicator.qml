// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the widget LinearProgressIndicator
// (progress_indicator.dart) with its Material 3 defaults of 2023.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A bar that shows how far something has come, or, indeterminate, that something is going
// on. The value, its range and indeterminate are those of Qt's ProgressBar; the source's
// "value: null" is indeterminate.
//
//     LinearProgressIndicator {
//         anchors.left: parent.left
//         anchors.right: parent.right
//         value: 0.4
//     }
//
// The bar is as high as minHeight unless it is given a height. It has no width of its own:
// the source's bar takes the width it is offered, so give it one, with anchors or a layout.
//
// Indeterminate, two lines run over the track one after the other, in a cycle of 1800 ms
// (progress_indicator.dart:25). The animation begins when the indicator is created or
// becomes indeterminate, and runs only while the indicator is indeterminate and visible.
//
// For assistive technology the indicator is a progress bar with its value; indeterminate,
// it is an indicator without a value. It takes no input and no focus.
//
// The look is the source's of 2023, its default (progress_indicator.dart:609). Not ported:
// the look of 2024 with the track gap and the stop indicator, valueColor and controller.
//
// Known deviation from the source: an indeterminate indicator with a borderRadius is not
// clipped to its rounded outline (progress_indicator.dart:654-657). A line that is shorter
// than its thickness lies at an end of the bar for a few frames and is not cut by the
// corner there.
T.ProgressBar {
    id: control

    // The color of the lines: primary (progress_indicator.dart:1594)
    property color color: control.Theme.colorScheme.primary

    // The color of the track: secondaryContainer (progress_indicator.dart:1597)
    property color backgroundColor: control.Theme.colorScheme.secondaryContainer

    // The height of the bar (progress_indicator.dart:1600, 638)
    property real minHeight: 4

    // The radius of the corners of the track and of the lines; the source's borderRadius
    // with the same value for every corner (progress_indicator.dart:482, 232-234). None by
    // default: the defaults of 2023 name none (progress_indicator.dart:1587-1601). A
    // radius that is too long for a piece is shortened to half of its shorter side, as the
    // source's rounded rectangle does it (flutter 3.47.9:
    // engine/src/flutter/lib/ui/geometry.dart:1378-1383).
    property real borderRadius: 0

    // For measuring and tests. The track, the whole bar, is background. indicatorItem is
    // the line from the start to the value, or, indeterminate, the first of the two lines;
    // indicator2Item is the second line. Each is null while it is not painted.
    readonly property Item indicatorItem: line1.painted ? line1 : null
    readonly property Item indicator2Item: line2.painted ? line2 : null

    // BoxConstraints(minWidth: double.infinity, minHeight: minHeight)
    // (progress_indicator.dart:638): all the width there is, which an item cannot ask for.
    implicitWidth: 0
    implicitHeight: control.minHeight

    // The source's role is progressBar with a value, and loadingSpinner without one when
    // there is no value (progress_indicator.dart:148-162). Qt gives its ProgressBar the
    // role ProgressBar, which carries a value, in both cases; Indicator is a role
    // without one (doc.qt.io/qt-6/qaccessible.html#Role-enum).
    Accessible.role: control.indeterminate ? Accessible.Indicator : Accessible.ProgressBar

    // The track is painted in the pieces the lines leave free, not as one bar below them
    // (progress_indicator.dart:268-350), in the source's order. So an end of a line that
    // lies between two pixels shows what is behind the bar there, as in the source, and
    // with a borderRadius each piece has its own round ends.
    background: Item {
        ProgressSpan {
            span: motion.trackBeforeLine1
            mirrored: control.mirrored
            radius: control.borderRadius
            color: control.backgroundColor
        }

        ProgressSpan {
            id: line1

            span: motion.line1
            mirrored: control.mirrored
            radius: control.borderRadius
            color: control.color
        }

        ProgressSpan {
            span: motion.trackBetweenLines
            mirrored: control.mirrored
            radius: control.borderRadius
            color: control.backgroundColor
        }

        ProgressSpan {
            id: line2

            span: motion.line2
            mirrored: control.mirrored
            radius: control.borderRadius
            color: control.color
        }

        ProgressSpan {
            span: motion.trackAfterLine2
            mirrored: control.mirrored
            radius: control.borderRadius
            color: control.backgroundColor
        }
    }

    LinearProgressMotion {
        id: motion

        indeterminate: control.indeterminate
        // (value - from) / (to - from), within 0..1: the source's value, clamped
        // (progress_indicator.dart:265)
        position: control.position
    }

    // The clock of the lines: an animation of the scene, so that it runs with the frames
    // and with whatever drives the scene's animations. It counts the milliseconds of one
    // cycle and begins again, as the source's controller repeats
    // (progress_indicator.dart:599-605).
    NumberAnimation {
        target: motion
        property: "clock"
        from: 0
        to: motion.cycle
        duration: motion.cycle
        loops: Animation.Infinite
        running: control.indeterminate && control.visible
    }
}
