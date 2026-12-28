// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its RawChip (chip.dart) with tapEnabled false or
// without onPressed and onSelected.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A chip that may be one that takes no tap: what Chip, which never takes one, and InputChip,
// which may, are made of. Not for apps. The other three always take one while they are enabled
// (action_chip.dart:225, choice_chip.dart:221, filter_chip.dart:250), and carry nothing of this.
// The reference C below is chip.dart.
//
// The type says whether the chip takes a tap in the interactive of its defaults. One that does
// not, the source's with tapEnabled false or without onPressed and onSelected (C:997-1001),
// keeps its colors, but takes no tap, focus or key and shows no hover, focus or press, also not
// while its delete button has the focus (ink_well.dart:1180-1191, 1397-1400); the items in it,
// the delete button among them, keep their own input. A press beside them goes to what lies
// behind the chip, a list for example (listtile/pressblocker.h); the source's chip keeps it from
// what lies behind and gives it to what is around it only. For assistive technology it is a text
// and no button (button: tapEnabled, C:1485).
//
// Known deviation from the source: a chip that takes no tap is not focusable there
// (ink_well.dart:1397-1400, 1456; flutter: widgets/focus_scope.dart:729). Here no key and no
// tap focuses it either, but Qt tells assistive technology of every StaticText that it is
// focusable, over Accessible.focusable (Qt 6.11.3: QAccessibleQuickItem::state()), as of a
// Label.
RawChip {
    id: control

    sensesHover: control.defaults.interactive

    Accessible.role: control.defaults.interactive ? Accessible.Button : Accessible.StaticText
    // Qt makes a text read-only and leaves that when it becomes a button again
    Accessible.readOnly: !control.defaults.interactive

    // no focus at all, and one that has it gives it up first (listtile/pressblocker.h)
    focusPolicy: blocker.active ? Qt.NoFocus : Qt.TabFocus

    // the release of a key whose press RawChip kept from the template
    Keys.onReleased: event => {
        event.accepted = control.keepsFromTemplate(event.key);
    }

    // No press of a mouse or a finger, nor does the chip look as if it took one
    // (listtile/pressblocker.h): its delete button keeps its presses, and the others go to what
    // lies behind the chip
    PressBlocker {
        id: blocker

        target: control
        active: !control.defaults.interactive
    }
}
