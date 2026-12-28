// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the check boxes of its DataTable
// (data_table.dart:879-921).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The check box of a row, or without one that in the heading of a DataTable. Not for apps. It has
// no state of its own: a tap changes the rows, and the box follows them.
CheckBox {
    id: control

    required property DataTableLayout table
    property DataRowFrame row: null

    padding: 0
    tristate: control.row === null
    checkState: control.row === null ? control.table.headingCheckState : control.row.selected ? Qt.Checked : Qt.Unchecked
    enabled: control.row === null || control.row.selectable

    // CheckBox.qml gives a tristate box a function of its own where there is none
    Component.onCompleted: control.nextCheckState = () => control.checkState
    onClicked: {
        if (control.row === null)
            control.table.tapHeadingCheckBox();
        else
            control.row.tap();
    }

    // the row's cursor does not hold for it
    HoverHandler {
        enabled: control.row !== null
        cursorShape: Qt.ArrowCursor
    }
}
