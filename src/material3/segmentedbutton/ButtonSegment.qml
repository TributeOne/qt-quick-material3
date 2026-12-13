// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its ButtonSegment (segmented_button.dart:20).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQml

// One segment of a SegmentedButton, as it is declared: a description, not an item. The
// button draws a segment for each and tells them apart by their index:
//
//     SegmentedButton {
//         selected: [0]
//         onSelectionChanged: selection => selected = selection
//
//         ButtonSegment { label: qsTr("Day") }
//         ButtonSegment { label: qsTr("Week"); iconName: "date_range" }
//     }
//
// Not ported: value (the button takes the index) and a segment without a label (an icon
// alone, segmented_button.dart:30, 580); every segment has a label.
QtObject {
    // The text of the segment (segmented_button.dart:41)
    property string label

    // The icon before the label, by its name as Icon has it; empty for none
    // (segmented_button.dart:38)
    property string iconName

    // The message of the segment's tooltip; empty: no tooltip (segmented_button.dart:63,
    // 647-648)
    property string tooltip

    // Whether the segment can be selected (segmented_button.dart:47, default true at :29). A
    // disabled segment has the disabled colors and takes no tap and no focus.
    property bool enabled: true

    // The objectName of the button that is drawn for the segment, for tests and tools that
    // find it by that. Not in the source.
    property string buttonObjectName
}
