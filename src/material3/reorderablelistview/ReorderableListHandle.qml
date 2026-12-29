// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the default drag handle of its ReorderableListView
// (reorderable_list.dart); with its color in Material 3 Expressive from Jetpack Compose Material 3
// 1.5.0 (https://github.com/androidx/androidx, tokens/ReorderListTokens.kt).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License. Copyright 2025 The
// Android Open Source Project. Used under the Apache License 2.0. For both see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The handle a ReorderableListView puts on each of its rows where a mouse is used, and nothing an
// app uses: the icon drag_handle (reorderable_list.dart:435) in the color of the icon theme.
//
// It covers what is below it for a mouse, as the source's mouse region does (flutter:
// widgets/basic.dart:7437-7447): the row is not hovered there, and not clicked, nor
// is a TapHandler in it, since Qt gives a handler no point that an item has.
ReorderableDragStartListener {
    id: root

    // That of the row while it is dragged, else null
    property ReorderProxyMotion motion: null
    property int cursorShape: Qt.OpenHandCursor

    // The part, for tests
    readonly property Item iconItem: icon

    Icon {
        id: icon

        // the icon theme's without a color of its own (constants.dart:63, 69)
        readonly property color plain: root.Theme.dark ? "#ffffffff" : "#dd000000"

        name: "drag_handle"
        // compose material3: tokens/ReorderListTokens.kt:43-44 (OnTertiaryContainer)
        color: root.motion ? root.motion.mixed(icon.plain, root.Theme.colorScheme.onTertiaryContainer, root.motion.colorShare) : icon.plain
    }

    HoverHandler {
        blocking: true
        cursorShape: root.cursorShape
    }
}
