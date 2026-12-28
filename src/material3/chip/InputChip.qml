// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its InputChip (input_chip.dart:93) with the
// Material 3 defaults (generated/input_chip_defaults_m3.g.dart) on its RawChip (chip.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A chip that stands for something the person put in, a contact in the line of recipients for
// example: the source's InputChip. What it shares with the other chips is said in RawChip.qml.
//
// It can be selected, tapped and deleted, each if the app wants it:
// - checkable is the source's chip with onSelected: a tap toggles checked, the source's selected.
// - Without it, as it is from the start, a tap is the source's onPressed: clicked(). The two
//   exclude each other there (chip.dart:1008), as here.
// - deletable with deleted() is the source's onDeleted (RawChip.qml).
// - interactive false is a chip with neither onSelected nor onPressed: it takes no tap
//   (PassiveChip.qml). If it
//   can be deleted it keeps its colors; if not it looks disabled (input_chip.dart:270).
// - enabled false is the source's isEnabled false. The chip keeps its callbacks there, so unlike
//   the other chips it shows its tooltip while it is disabled too (chip.dart:1421-1423).
// avatar, showCheckmark, tooltip, deleteIcon and deleteButtonTooltipMessage are the source's.
//
// It has no elevation, also not while it is pressed (generated/input_chip_defaults_m3.g.dart:13;
// chip.dart:1332-1333).
PassiveChip {
    id: control

    // Whether the chip takes a tap: whether the source's has onPressed or onSelected
    property bool interactive: true

    defaults: ChipDefaults {
        id: values

        control: control
        interactive: control.interactive
        // one that a tap does not select, as most are, is a plain button until an app selects it
        tellsSelection: control.interactive && (control.checkable || control.checked)
        tooltipWhileDisabled: true
        // input_chip.dart:270
        active: control.enabled && (control.interactive || control.deletable)
        // iconTheme and checkmarkColor (generated/input_chip_defaults_m3.g.dart:55-59, 76-81)
        iconColor: !values.active ? values.colors.onSurface : values.selected ? values.colors.primary : values.colors.onSurfaceVariant
        // no pressElevation in the defaults (chip.dart:1332-1333)
        pressElevation: 0
    }
}
