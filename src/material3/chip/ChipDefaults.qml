// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the Material 3 defaults of its chips
// (generated/filter_chip_defaults_m3.g.dart, choice_chip.dart:281-396,
// generated/chip_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// What a type of chip is, and the colors and the elevations it has for its states: what the
// source's types hand to their RawChip. Not for apps: a helper of RawChip, whose defaults it is.
// As it stands it is a FilterChip or a ChoiceChip, whose values are the same, flat and elevated
// (the references DEF below are lines of generated/filter_chip_defaults_m3.g.dart, CC those of
// choice_chip.dart). The colors of Chip are those of a flat chip that is not selected (CD,
// generated/chip_defaults_m3.g.dart). The other types set what is another one with them.
//
// That these values stand beside the chip and not in it costs a FilterChip seven bindings, 247
// in place of 240 with the same 57 objects; a Chip has 46 objects and 181 bindings, an InputChip
// 58 and 255 (Qt 6.11.3, each with a text and nothing else).
QtObject {
    id: root

    required property T.AbstractButton control

    // Whether the chip takes a tap, the focus and a key, and shows a state (PassiveChip.qml)
    property bool interactive: true
    // Whether it is one that can be selected: with Material 3 Expressive springs move its slots
    // (chipmotion.h)
    property bool selectable: true
    // Whether assistive technology is told that it is selected or not
    property bool tellsSelection: true
    // Whether it shows its tooltip while it is disabled. The source shows it with onPressed or
    // onSelected (chip.dart:1423), which a disabled chip of most types does not have
    // (filter_chip.dart:250, choice_chip.dart:221, action_chip.dart:225).
    property bool tooltipWhileDisabled: false

    // The source's _ChipVariant.elevated
    property bool elevated: false
    // The source's isEnabled: whether the chip looks enabled and its delete icon can be used
    property bool active: root.control.enabled

    readonly property colorScheme colors: root.control.Theme.colorScheme
    readonly property bool selected: root.control.checked
    // onSurface.withOpacity(0.12) (DEF:48, 86), which keeps 8 bits of the opacity (flutter
    // 3.47.9: engine/src/flutter/lib/ui/painting.dart:345-348)
    readonly property color faintOnSurface: Qt.rgba(root.colors.onSurface.r, root.colors.onSurface.g, root.colors.onSurface.b, Math.round(255 * 0.12) / 255)

    // labelStyle (DEF:35-41, CC:305-311, CD:24-26)
    property color labelColor: !root.active ? root.colors.onSurface : root.selected ? root.colors.onSecondaryContainer : root.colors.onSurfaceVariant
    // color (DEF:44-60, CC:314-334, CD:29): a flat chip has none but while it is selected
    property color fillColor: !root.active ? (root.selected || root.elevated ? root.faintOnSurface : "#00000000") : root.selected ? root.colors.secondaryContainer : root.elevated ? root.colors.surfaceContainerLow : "#00000000"
    // iconTheme (DEF:90-95, CC:366-371, CD:49-50) and checkmarkColor (DEF:69-73, CC:345-349),
    // which are the same in every chip that has a check mark
    property color iconColor: !root.active ? root.colors.onSurface : root.selected ? root.colors.onSecondaryContainer : root.colors.primary
    // deleteIconColor (DEF:76-80, CD:41)
    property color deleteIconColor: !root.active ? root.colors.onSurface : root.selected ? root.colors.onSecondaryContainer : root.colors.onSurfaceVariant
    // side (DEF:83-87, CC:359-363, CD:44-46): transparent while selected and when elevated
    property color sideColor: root.selected || root.elevated ? "#00000000" : root.active ? root.colors.outlineVariant : root.faintOnSurface
    // elevation (DEF:25-29, CC:297-299, CD:13) and pressElevation (DEF:32, CC:302). Chip
    // names none (chip.dart:1332-1333), and is never pressed.
    property real elevation: root.elevated && root.active ? 1 : 0
    property real pressElevation: 1
    // shadowColor (DEF:63, CC:337-339, CD:32). The defaults have no selectedShadowColor, which
    // leaves a selected chip the Material's own, the scheme's too (chip.dart:1338-1341, 1387;
    // material.dart:459-460)
    property color shadowColor: root.selected || root.elevated ? root.colors.shadow : "#00000000"
}
