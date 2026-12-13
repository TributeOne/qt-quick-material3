// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the size and the ring of its Radio (radio.dart) with
// the defaults of Material 3 (generated/radio_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The picture of a radio button: the ring, the dot in it and the radial reaction below it, in
// the box the source's Radio has. The indicator of RadioButton and of RadioListTile, not an
// interface for apps.
//
// The box is 48 by 48 where padded is true (MaterialTapTargetSize.padded), 40 by 40 where it is
// false (shrinkWrap), changed by the density of the theme (radio.dart:713-723,
// generated/radio_defaults_m3.g.dart:83): 8 less on the desktop. A check box is not changed by
// it.
//
// The ring is a stroke of 2 along a circle of radius 8 (radio.dart:33, 725-741, 840-842): the
// outer two pixels of a circle of 9. The dot has the radius 4.5 times the position (:848-851),
// from 0 to 1 in 200 ms and back; the reaction is a circle of radius 20 (toggle/togglemotion.h),
// which reaches out of the box of the desktop, as in the source.
//
// The parts, for measuring and tests (read-only): ringItem, dotItem and reactionItem. The last
// two are null until they are first seen.
RadioLook {
    id: root

    // MaterialTapTargetSize.padded: 8 more
    property bool padded: false

    readonly property alias ringItem: ring

    readonly property point density: root.Theme.visualDensity.baseSizeAdjustment

    colorScheme: root.Theme.colorScheme
    implicitWidth: root.Theme.minInteractiveDimension - (root.padded ? 0 : 8) + root.density.x
    implicitHeight: root.Theme.minInteractiveDimension - (root.padded ? 0 : 8) + root.density.y

    Rectangle {
        id: ring

        x: (root.width - 18) / 2
        y: (root.height - 18) / 2
        width: 18
        height: 18
        radius: 9
        // Colors.transparent (generated/radio_defaults_m3.g.dart:86-87)
        color: "#00000000"
        border.width: 2
        border.color: root.color
        border.pixelAligned: false
    }
}
