// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the line between the rows of its
// DataTable (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Window
import Material3

// Divider.createBorderSide() in the border of a row (data_table.dart:1152-1164). Not for apps.
Rectangle {
    id: root

    required property DataTableLayout table

    width: root.table?.width ?? 0
    // a width of 0 is one pixel of the screen (flutter: painting/borders.dart:113-114)
    height: (root.table?.dividerThickness ?? 0) > 0 ? root.table.dividerThickness : 1 / Screen.devicePixelRatio
    color: root.Theme.colorScheme.outlineVariant // generated/divider_defaults_m3.g.dart:17
}
