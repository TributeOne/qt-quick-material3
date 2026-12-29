// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the proxy decorator of its ReorderableListView
// (reorderable_list.dart); with its form in Material 3 Expressive from Jetpack Compose Material 3
// 1.5.0 (https://github.com/androidx/androidx): the container of a dragged ListItem (ListItem.kt,
// ListItemDefaults.kt, tokens/ReorderListTokens.kt).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License. Copyright 2022 The
// Android Open Source Project, Copyright 2025 The Android Open Source Project. Used under the
// Apache License 2.0. For both see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// What lies behind the dragged row of a ReorderableListView that has no proxyDecorator of its
// own, and nothing an app uses: a Material, which is the color scheme's surface with square
// corners (material.dart:455, 506, theme_data.dart:548), that rises
// (reorderable_list.dart:484-494). In Material 3 Expressive it becomes the container of a dragged
// list item. How far it is, says motion (reordermotion.h).
Item {
    id: root

    required property ReorderProxyMotion motion

    // The parts, for measuring and tests
    readonly property Item background: container
    readonly property Item shadowItem: shadow

    ElevationShadow {
        id: shadow

        anchors.fill: container
        elevation: root.motion.elevation
        // Material's shadowColor (material.dart:460)
        color: root.Theme.colorScheme.shadow
        radius: container.radius
    }

    Rectangle {
        id: container

        anchors.fill: parent
        // compose material3: tokens/ReorderListTokens.kt:37-38 (CornerLarge)
        radius: Math.max(0, Shapes.large * root.motion.shapeShare)
        // compose material3: tokens/ReorderListTokens.kt:22-23 (TertiaryContainer)
        color: root.motion.mixed(root.Theme.colorScheme.surface, root.Theme.colorScheme.tertiaryContainer, root.motion.colorShare)
    }
}
