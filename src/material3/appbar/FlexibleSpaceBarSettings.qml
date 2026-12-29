// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its FlexibleSpaceBarSettings
// (flexible_space_bar.dart:380-450).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick

// How large the bar around a FlexibleSpaceBar is at the moment: the source's
// FlexibleSpaceBarSettings, an object that is handed on where the source has an inherited
// widget. A SliverAppBar has one, its settings, and gives it to the FlexibleSpaceBar that is its
// flexibleSpace; an app hands it to one that lies deeper, or makes one for a bar of its own.
QtObject {
    // How opaque the texts of the toolbar are
    property real toolbarOpacity: 1
    // The height of the bar when it is collapsed and expanded, and now, without a stretch
    property real minExtent: 0
    property real maxExtent: 0
    property real currentExtent: 0
    property bool isScrolledUnder: false
    // Whether the title leaves room for a leading item
    property bool hasLeading: true
    // Set by SliverAppBar only: these are the bar's own
    property bool ofABar: false
}
