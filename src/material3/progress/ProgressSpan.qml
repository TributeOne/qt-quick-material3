// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): drawLinearIndicator of its
// _LinearProgressIndicatorPainter (progress_indicator.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick

// A piece of LinearProgressIndicator's bar, a line or a piece of its track, and nothing an
// app uses: it may change with the indicator at any time. It lies in the bar, its parent.
Rectangle {
    id: root

    // From where to where, as shares of the bar's width from the start of the bar: x is
    // the start, y the end (LinearProgressMotion)
    required property point span
    // Whether the bar starts at the right
    required property bool mirrored
    // Nothing is painted for an empty span (progress_indicator.dart:221-223).
    readonly property bool painted: root.span.y - root.span.x > 0

    // progress_indicator.dart:225-229
    x: (root.mirrored ? 1 - root.span.y : root.span.x) * root.parent.width
    width: (root.span.y - root.span.x) * root.parent.width
    height: root.parent.height
    visible: root.painted
    // The source's paints are antialiased (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:1381-1387): an end between two pixels
    // covers a part of one.
    antialiasing: true
}
