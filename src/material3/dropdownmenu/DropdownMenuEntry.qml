// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its DropdownMenuEntry (dropdown_menu.dart:74).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQml

// One entry of a DropdownMenu, as it is declared: a description, not an item. The menu makes an
// item for each when it first opens.
//
//     DropdownMenuEntry { value: "de"; label: qsTr("Germany"); leadingIcon: "flag" }
//
// Not ported: labelWidget and style (dropdown_menu.dart:121, 139).
QtObject {
    // What selected() of the DropdownMenu gives, and what initialSelection is compared with
    property var value

    // The text in the menu, which the field gets when the entry is chosen
    property string label

    // The icons before the label and at the end of the entry, by their names as Icon has them;
    // empty for none
    property string leadingIcon
    property string trailingIcon

    // A disabled entry cannot be chosen, and the arrow keys pass it by
    property bool enabled: true
}
