// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the DataColumn of its DataTable
// (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A column of a DataTable with its heading: the source's DataColumn (data_table.dart:41), with its
// names. DataTable.qml has the whole.
//
// - label: the heading, in the table's headingTextStyle and in one line. labelContent is an item
//   in place of it.
// - tooltip: shown over the heading, for a label that is short.
// - numeric: the cells and the heading are on the right.
// - sortable: a tap on the heading gives sort(columnIndex, ascending), the source's onSort, which
//   has a column with it be one that sorts. columnIndex is the place of the column among those of
//   the table; ascending is true for another column than the sorted one and otherwise the other
//   direction. The heading has room for the arrow then, also where the table is sorted by another.
// - columnWidth: how wide the column is, one of TableColumnWidths, with the space around its cells.
//   Undefined for the rule in DataTable.qml.
// - headingRowAlignment: where the label and the arrow are in the heading, from its start on:
//   DataColumn.Start, the default, Center, End, SpaceBetween, SpaceAround or SpaceEvenly. In a
//   numeric column the start is on the right.
// - mouseCursor: over the heading. Undefined for none.
// - visible: a column that is not has no place, and its cells have none either. It is still counted
//   in columnIndex, sortColumnIndex and the order of the cells.
//
// A label does not shrink: one that is wider than its column reaches out of it.
//
// Not ported: a label that shares the heading's room with the arrow (Expanded), cursors by state.
DataColumnFrame {
    id: root

    property string label
    property string tooltip

    labelItem: text

    // the button of a column that sorts tells it then
    Accessible.role: Accessible.ColumnHeader
    Accessible.name: root.label
    Accessible.ignored: root.interactive

    Label {
        id: text

        text: root.label
        textFormat: Text.PlainText
        visible: root.labelContent === null
        font: root.table ? root.table.headingTextStyle.font : root.Theme.textTheme.titleSmall.font
        lineHeight: root.table ? root.table.headingTextStyle.pixelLineHeight : root.Theme.textTheme.titleSmall.pixelLineHeight
        color: root.table?.headingTextColor ?? root.Theme.colorScheme.onSurface
        horizontalAlignment: root.table?.mirrored && !text.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
        // the column says it
        Accessible.ignored: true
    }

    AttachedTooltip {
        target: root.buttonItem ?? root
        message: root.tooltip
    }
}
