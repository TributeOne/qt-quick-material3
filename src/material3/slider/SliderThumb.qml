// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the thumb of its Slider,
// RoundSliderThumbShape (slider_parts.dart:688-784).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The thumb of a slider, its handle: a circle with a shadow. Not an interface for apps.
Item {
    id: root

    property color color
    property real elevation: 1

    // The radius is 10, enabled or disabled (slider_parts.dart:691, 703)
    implicitWidth: 20
    implicitHeight: 20

    // Canvas.drawShadow in Colors.black (slider_parts.dart:780), of a disabled thumb too
    ElevationShadow {
        anchors.fill: parent
        radius: root.width / 2
        elevation: root.elevation
        color: "#ff000000"
    }

    Rectangle {
        anchors.fill: parent
        radius: root.width / 2
        color: root.color
    }
}
