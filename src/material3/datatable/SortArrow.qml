// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the arrow of a sorted column in its
// DataTable (data_table.dart:1503-1517).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// Not for apps: DataColumnFrame moves it. Its opacity is that of the fade.
Item {
    id: root

    // How far the arrow is turned
    property real halfTurns: 0
    readonly property alias glyphItem: glyph

    implicitWidth: 16
    implicitHeight: 16

    Icon {
        id: glyph

        // it is moved up as it stands, however it is turned (data_table.dart:1511-1512)
        y: -1.5
        name: "arrow_upward"
        size: 16
        rotation: root.halfTurns * 180
    }
}
