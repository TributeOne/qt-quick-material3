// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its DataTable (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A table whose columns are as wide as what is in them, with a check box for every row that can be
// selected: the source's DataTable (data_table.dart:459), an extra type of this style
// (docs/decisions/0015), with its names. Its children are the columns, DataColumn, and the rows,
// DataRow, whose children are the cells, DataCell, one for each column:
//
//     DataTable {
//         DataColumn { label: qsTr("Name") }
//         DataColumn { label: qsTr("Count"); numeric: true }
//
//         DataRow {
//             DataCell { text: qsTr("Alpha") }
//             DataCell { text: "12" }
//         }
//         DataRow {
//             DataCell { text: qsTr("Beta") }
//             DataCell { text: "3" }
//         }
//     }
//
// Where the source takes lists, a Repeater makes the children: of the rows from a model, and
// likewise of the columns or of the cells in a row. What is no column and no row among the
// children, a Repeater for example, has no place in the table. A row has one cell for each column,
// as the source asserts (DT:517-520): one that lacks leaves its place empty, one too many is not
// shown. A column that is hidden has no place, with its cells, and a hidden row none either.
//
//     DataTable {
//         sortColumnIndex: items.sortColumn
//         sortAscending: items.ascending
//
//         DataColumn {
//             label: qsTr("Name")
//             sortable: true
//             onSort: (columnIndex, ascending) => items.sortBy(columnIndex, ascending)
//         }
//         DataColumn { label: qsTr("Count"); numeric: true }
//
//         Repeater {
//             model: items
//
//             DataRow {
//                 id: row
//
//                 required property string name
//                 required property int count
//                 required property bool chosen
//                 required property int index
//
//                 selectable: true
//                 selected: row.chosen
//                 onToggled: selected => items.setProperty(row.index, "chosen", selected)
//
//                 DataCell { text: row.name }
//                 DataCell { text: row.count }
//             }
//         }
//     }
//
// forceLayout() places the columns and the rows at once. It is needed where a model only moves rows
// of a Repeater, which Qt does not tell (childlayout.h): after ListModel.move(), for example, or
// in a sort() that nothing but the order of the model follows.
//
// Short references in the files of this part: DT is data_table.dart.
//
// The size. A table without a width is as wide as its cells want, and it has the height of its
// rows. It does not scroll: it goes into a Flickable, or into a PaginatedDataTable, which has a
// few rows at a time. All rows are there at once and all of them are asked for the width of a
// column, as in the source, which advises the same for many rows (DT:396-409). With a width of
// its own the table has just that: the columns with a flex share the room that is left, or all
// columns alike; with less room than they want they become narrower and the texts in the cells
// wrap, down to the longest word. To fill a view and scroll where that is too narrow:
//
//     width: Math.max(implicitWidth, view.width)
//
// DataColumn.columnWidth has the widths of the source's Table (tablecolumnwidth.h). Without one a
// column is as wide as its widest cell, and the only column that is not numeric gets the room
// that is left (DT:1231-1237).
//
// A row is dataRowMinHeight high, or as high as its highest cell, up to dataRowMaxHeight: both are
// 48, and Infinity as the second lets the rows grow with their texts. A text that is higher is cut
// off. headingRowHeight is 56, horizontalMargin, before the first and after the last column, 24,
// columnSpacing, between two of them, 56. checkboxHorizontalMargin is that on both sides of the
// check boxes; without it, which is a value below 0 or undefined, they have horizontalMargin before
// them and half of it after them, and the first column another half before it. None of these is
// scaled with Theme.textScale, and none follows Theme.visualDensity.
//
// Selecting. A row with selectable: true turns its selected with a tap and tells it with
// toggled(). As soon as one row of the table can be selected, each has a check box, a disabled one
// where it cannot, and so has the heading: checked with all of them, partially checked with some.
// A tap on that one selects all rows, or none when all were selected, tells it with toggled() of
// every row it turns, and then with selectAll(checked). With selectsAllRows: false it only gives
// selectAll(), for a table that does not show all of its rows; that is what the source does with
// an onSelectAll. showCheckboxColumn: false leaves the check boxes out; a tap still selects.
//
// Sorting. The app sorts, as in the source: a tap on the heading of a column with sortable: true
// gives its sort(columnIndex, ascending), and sortColumnIndex and sortAscending say where the arrow
// is and where it points, up for ascending. sortColumnIndex: -1 is none, the source's null. The
// arrow comes and goes in 150 ms along fastOutSlowIn and turns in 150 ms along easeIn; one that
// comes has its direction at once (DT:1407-1518). A change that nobody sees is shown at once.
//
// The looks. dataTextStyle is bodyMedium, headingTextStyle titleSmall, with their colors in
// dataTextColor and headingTextColor. Between the rows is a line of dividerThickness, 1, in
// outlineVariant; 0 is the thinnest that the screen has. With showBottomBorder it is below every
// row, the heading and the last one too. A selected row has primary at 8 %. dataRowColor and
// headingRowColor are colors for the states of a row (statecolors.h), and DataRow.color is one
// that takes the place of dataRowColor in its row. border is a grid over the table (tableborder.h).
// Where a mouse is over a row, where it has the focus of the keyboard and where it is pressed the
// row has the theme's colors as below a ListTile, and at once, without a fade (DT:877). That ink
// lies below the color of the row, as in the source: behind an opaque one it cannot be seen.
//
// Input. Tab goes to the check box of the heading, to the headings that sort, and through the rows:
// to each that reacts, to its check box and to what is in its cells. Space, Return and Enter tap. A
// cell with a handler for one of its signals takes the taps itself and shows them in itself, and
// Tab stops at it.
//
// Assistive technology is told a table, column headers, rows and cells with their texts, the check
// boxes and which rows are selected. Qt 6.11 has no attached property for the place of a cell in its
// row and column or for the size of a table: the headers are not told as those of a cell. A row
// that reacts is a button too, named after its cells.
//
// In a mirrored layout (LayoutMirroring) the columns go from right to left. A numeric column has
// its texts on the right in both.
//
// With Theme.Material3Expressive the table is the same: the source has no other form of it, and
// Compose Material 3 has no table. The check boxes have the form of that level.
//
// Known deviations from the source: a row is one stop of the keyboard, where every cell of it is
// one there. When the row, the heading or the cell with the focus goes, nobody has it, where the
// source gives it back to what had it before (flutter: widgets/focus_manager.dart:233). An app's
// item in a cell or in a heading has its own font and color and not those of the table; an Icon
// among them too. One color holds for all lines of border, rounded corners only where the outer
// four are alike, and a line has 0 for none where the source has BorderStyle.none. The splash has
// the pressed color, or base, whatever other states the row has at that moment.
//
// Not ported: DataTableTheme, decoration (an item behind the table does it), clipBehavior,
// sortIconBuilder, the deprecated dataRowHeight, the fade of headingTextStyle to another one
// (DT:979), cursors by state and the keys. The source's onHover is DataRow.hovered.
DataTableLayout {
    id: root

    // The line below the heading
    readonly property Item headingDividerItem: headingDivider
    // Null without a border
    readonly property Item borderItem: borderLines.item as Item

    dataTextStyle: root.Theme.textTheme.bodyMedium // DT:1032
    dataTextColor: root.dataTextStyle.color
    headingTextStyle: root.Theme.textTheme.titleSmall // DT:969
    headingTextColor: root.headingTextStyle.color
    mirrored: root.LayoutMirroring.enabled

    Accessible.role: Accessible.Table

    // The decoration of the heading's row (DT:1150-1172)
    Rectangle {
        width: root.width
        height: root.headingRowHeight
        color: root.headingRowColor.base
        visible: root.headingRowColor.base.valid
    }

    DataTableDivider {
        id: headingDivider

        table: root
        y: root.headingRowHeight - height
        visible: root.showBottomBorder
    }

    // Over the cells (flutter: rendering/table.dart:1517-1525)
    Loader {
        id: borderLines

        z: 1
        active: root.border.visible

        sourceComponent: TableBorderLines {
            table: root
        }
    }
}
