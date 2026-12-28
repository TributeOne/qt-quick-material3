// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Chip (chip.dart:668) with the Material 3
// defaults (generated/chip_defaults_m3.g.dart) on its RawChip.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A chip that shows something and does nothing when it is tapped: the source's Chip. What it
// shares with the other chips is said in RawChip.qml.
//
// It takes no tap, no focus and no key and shows no state, and a press on it goes to what lies
// behind it (PassiveChip.qml). It can be deleted: with deletable it has a delete
// button at its end, which tells deleted() and is the one thing in it that takes a tap, the
// focus and a key. avatar, deletable, deleteIcon and deleteButtonTooltipMessage are the source's;
// the delete icon is Icons.cancel, a cross in a disc, where the other chips have a plain cross.
// For assistive technology it is a text, the label, and its delete button a button in it.
//
// The source's Chip has no selected, onSelected, onPressed, tooltip and isEnabled: checkable,
// checked, showCheckmark, clicked() and tooltip are not for it. With
// Qt's enabled false it has the colors of the source's defaults for a chip that is not enabled.
PassiveChip {
    id: control

    // _kDefaultDeleteIcon (chip.dart:52, 844-879)
    deleteIcon: "cancel"

    defaults: ChipDefaults {
        control: control
        // tapEnabled false (chip.dart:767)
        interactive: false
        selectable: false
        tellsSelection: false
        pressElevation: 0
    }
}
