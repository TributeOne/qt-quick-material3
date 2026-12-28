// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the DataRow of its DataTable
// (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A row of a DataTable, whose children are its DataCells: the source's DataRow
// (data_table.dart:149), with its names. DataTable.qml has the whole.
//
// - selectable: a tap on the row, or on its check box, turns selected and tells it with
//   toggled(selected). false is the source's row without onSelectChanged: it cannot be selected,
//   and beside others that can its check box is disabled. The default, as there.
// - selected: may be set and bound in any row. A tap turns it without breaking a binding.
// - color: the colors for the states of the row in place of the table's dataRowColor
//   (statecolors.h), color.base for one in all of them.
// - longPressed(): after 500 ms. A row with a handler for it reacts, also when it is not
//   selectable. The release after it is no tap. The keyboard has none, nor has the column of the
//   check boxes.
// - hovered: whether a mouse is over the row, while it reacts, and not over a cell that has taps
//   of its own. The source's onHover.
// - mouseCursor: over the row, but not over its check box. Undefined for none.
// - visible: a row that is not has no place, and is not selected with the others.
DataRowFrame {
    id: root

    // The parts, for tests
    readonly property alias fillItem: fill
    readonly property alias dividerItem: divider

    Accessible.role: Accessible.Row
    Accessible.selectable: root.selectable
    Accessible.selected: root.selected

    // The decoration of the row: over the ink, which the source paints on the Material below the
    // table, and below the cells
    Rectangle {
        id: fill

        width: root.width
        height: root.height
        // data_table.dart:1095-1102, 1169
        color: root.ownFill.valid ? root.ownFill : root.selected ? Qt.alpha(root.Theme.colorScheme.primary, 0.08) : "#00000000"
        visible: color.a > 0
    }

    DataTableDivider {
        id: divider

        table: root.table
        // data_table.dart:1160-1164
        y: root.table?.showBottomBorder ? root.height - height : 0
    }
}
