// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its PaginatedDataTable
// (paginated_data_table.dart) with its DataTableSource (data_table_source.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A DataTable in a Card that shows a few rows of many at a time, with a header above and the
// buttons for the pages below: the source's PaginatedDataTable (paginated_data_table.dart:78), an
// extra type of this style (docs/decisions/0015), with its names. Its children are the columns;
// delegate is the form of a row, and is told with a required property index which row of all it
// is, from 0 on. In a DataRow and a DataCell table is the DataTable they lie in, so an id that they
// use has another name:
//
//     PaginatedDataTable {
//         width: parent.width
//         header: qsTr("Items")
//         rowCount: items.count
//
//         delegate: DataRow {
//             id: row
//
//             required property int index
//             readonly property var item: items.get(row.index)
//
//             DataCell { text: row.item.name }
//             DataCell { text: row.item.count }
//         }
//
//         DataColumn { label: qsTr("Name") }
//         DataColumn { label: qsTr("Count"); numeric: true }
//     }
//
// Short references in this file: PT is paginated_data_table.dart.
//
// The data. The source has an object for it, the DataTableSource, with four members; here they
// are properties:
// - rowCount: how many rows there are.
// - rowCountApproximate: the count is not known for sure (isRowCountApproximate). The footer says
//   "of about", there is always a next page, and rows after the last one are asked for too.
// - selectedRowCount: how many rows are selected, of all and not only of this page. Above 0 the
//   header says it in the place of its own text.
// - delegate: getRow(index). Only the rows of the page exist: what is selected is in the app's
//   data, not in the row. A row that waits for its data is what getRow() says with null; here
//   rowAvailable is a function that is given an index and says whether that row is there. The
//   first one that is not has a CircularProgressIndicator in each column that is not numeric, the
//   others are empty (PT:472-511). The function is asked when the page,
//   rowsPerPage, rowCount, rowCountApproximate, showEmptyRows, delegate or the function itself
//   changes, and with refresh(), the source's notifyListeners(). That also tells the rows of the
//   page their index anew: a row that reads its data by it, from a model that was sorted say,
//   reads it again and stays the same item. What is bound to a property that changes needs no
//   refresh(). After a change the rows are there with the next frame, as in the source; one that
//   is no longer on the page takes no input until then.
//
// The pages. rowsPerPage is 10, firstRowIndex the first row that is shown, 0 at first and settable
// for another start (initialFirstRowIndex). pageTo(rowIndex) goes to the page with that row. A new
// page, by a button or by pageTo(), is told with pageChanged(firstRowIndex). With
// rowsPerPageSelectable: true, in the source a handler for onRowsPerPageChanged, the footer
// offers the numbers in availableRowsPerPage, 10, 20, 50 and 100, as far as there are so many
// rows; the present one has to be in the list, as in the source, and is offered with a warning when
// it is not. A choice turns rowsPerPage, without breaking a binding, and is told with
// rowsPerPageSelected(rowsPerPage); the first row stays the first one. showFirstLastButtons adds
// the buttons for the first and the last page.
//
// A last page that is not full has empty rows, so that the table keeps its height. With
// showEmptyRows: false the room is there without their lines (PT:704-712).
//
// The header, 64 high, is there with a header text, with a headerContent, an item in its place, or
// with actions, a list of items at its end, IconButtons as a rule. The text is titleLarge; with
// selected rows titleMedium in secondary over a color of its own (PT:646-672). Icons and
// IconButtons among the actions are drawn at 54 % of whatever color they have, as in the source.
//
// The table has a line below every row. It is as wide as the card or as it wants, and scrolls
// sideways then; so does the footer, 56 high, which begins with its end. Both keep how far they
// were moved from there when a page is turned or the room changes. view is the Flickable of the
// table, for a ScrollBar or to scroll it. sortColumnIndex, sortAscending, showCheckboxColumn,
// selectsAllRows, headingRowColor, dividerThickness, the heights and the margins are those of
// DataTable. The check box in the heading selects the rows of this page and tells them one by
// one (DataRow.toggled()), then with selectAll(checked).
//
// arrowHeadColor is the color of the buttons in the footer.
//
// The rest is Card's: margin, color, elevation, radius and variant. A card without a width is as
// wide as the widest of its three parts.
//
// The texts are the source's in English, for translation (docs/decisions/0018):
// material_localizations.dart:1098-1107, 1162-1185.
//
// In a mirrored layout (LayoutMirroring) header, columns and footer go from right to left.
//
// With Theme.Material3Expressive the table is the same: the source has no other form of it, and
// Compose Material 3 has no table. The buttons and the menu have the forms of that level.
//
// Known deviations from the source:
// - The numbers of rows are offered by a Menu that opens over the button, and not by the menu
//   of a DropdownButton, which this library does not have (docs/decisions/0035). The button itself
//   is drawn as there. A choice changes rowsPerPage, which in the source the app does (PT:303-307).
// - In a layout from right to left "1–5 of 8" stays in the order of an English text.
// - The empty rows of a last page are not told to assistive technology; in a table with check
//   boxes the source tells a disabled one for each (data_table.dart:899-910, 1196-1207).
// - An item of the app in the header has its own font and color.
// - A focused row that goes with its page leaves the focus to nobody, as in DataTable.qml, and so
//   does a button of the footer that is disabled on the last page.
// - In a card without a width that is as wide as its header or its footer the table is as wide
//   too.
//
// Not ported: DataTableTheme, controller and primary (view is there), dragStartBehavior,
// sortIconBuilder, the deprecated dataRowHeight, and PageStorage, which keeps the page of a table
// that was closed: an app keeps firstRowIndex.
Card {
    id: root

    default property alias columns: table.data

    property string header
    property Item headerContent: null
    property list<Item> actions

    property alias delegate: pages.delegate
    property alias rowCount: pages.rowCount
    property alias rowCountApproximate: pages.rowCountApproximate
    property alias rowAvailable: pages.rowAvailable
    property int selectedRowCount: 0

    property alias rowsPerPage: pages.rowsPerPage
    property alias firstRowIndex: pages.firstRowIndex
    property alias showEmptyRows: pages.showEmptyRows
    property list<int> availableRowsPerPage: [10, 20, 50, 100] // PT:128-133
    property bool rowsPerPageSelectable: false
    property bool showFirstLastButtons: false
    property color arrowHeadColor: root.Theme.colorScheme.onSurfaceVariant

    property alias sortColumnIndex: table.sortColumnIndex
    property alias sortAscending: table.sortAscending
    property alias selectsAllRows: table.selectsAllRows
    property alias showCheckboxColumn: table.showCheckboxColumn
    property alias headingRowColor: table.headingRowColor
    property alias dividerThickness: table.dividerThickness
    property alias dataRowMinHeight: table.dataRowMinHeight
    property alias dataRowMaxHeight: table.dataRowMaxHeight
    property alias headingRowHeight: table.headingRowHeight
    property alias horizontalMargin: table.horizontalMargin
    property alias columnSpacing: table.columnSpacing
    property alias checkboxHorizontalMargin: table.checkboxHorizontalMargin

    readonly property alias view: view

    // The parts, for tests
    readonly property alias tableItem: table
    readonly property alias headerItem: heading
    readonly property alias titleItem: heading.label
    readonly property alias footerItem: footer

    signal pageChanged(int firstRowIndex)
    signal rowsPerPageSelected(int rowsPerPage)
    signal selectAll(bool checked)

    // The source asserts it (PT:163-168); once all that changes together has changed
    function checkOffer(): void {
        if (root.rowsPerPageSelectable && !root.availableRowsPerPage.includes(root.rowsPerPage))
            pages.warnNotOffered();
    }

    function pageTo(rowIndex: int): void {
        pages.pageTo(rowIndex);
    }

    function refresh(): void {
        pages.refresh();
    }

    onRowsPerPageChanged: Qt.callLater(root.checkOffer)
    onAvailableRowsPerPageChanged: Qt.callLater(root.checkOffer)
    onRowsPerPageSelectableChanged: Qt.callLater(root.checkOffer)
    Component.onCompleted: Qt.callLater(root.checkOffer)

    Item {
        id: content

        LayoutMirroring.enabled: root.LayoutMirroring.enabled
        LayoutMirroring.childrenInherit: true

        implicitWidth: Math.max(table.implicitWidth, footer.contentWanted, heading.shown ? heading.implicitWidth : 0)
        implicitHeight: footer.y + footer.height
        width: root.availableWidth

        PaginatedTableHeader {
            id: heading

            readonly property bool shown: root.header !== "" || root.headerContent !== null || root.actions.length > 0

            width: content.width
            height: heading.shown ? 64 : 0 // PT:660
            visible: heading.shown
            text: root.header
            titleContent: root.headerContent
            actions: root.actions
            selectedRowCount: root.selectedRowCount
        }

        SidewaysView {
            id: view

            y: heading.height
            width: content.width
            height: table.height
            contentWidth: table.width
            fromRight: root.LayoutMirroring.enabled

            DataTable {
                id: table

                width: Math.max(table.implicitWidth, view.width)
                showBottomBorder: true // PT:697
                onSelectAll: checked => root.selectAll(checked)
            }
        }

        PaginatedTableFooter {
            id: footer

            // the room of the rows that lack (PT:704-712)
            y: view.y + view.height + pages.missingRows * (isFinite(table.dataRowMaxHeight) ? table.dataRowMaxHeight : table.dataRowMinHeight)
            width: content.width
            pages: pages
            availableRowsPerPage: root.availableRowsPerPage
            rowsPerPageSelectable: root.rowsPerPageSelectable
            showFirstLastButtons: root.showFirstLastButtons
            arrowHeadColor: root.arrowHeadColor
        }

        DataTablePages {
            id: pages

            table: table
            waitingRow: Component {
                DataRow {
                    id: waiting

                    Repeater {
                        model: pages.indicators

                        DataCell {
                            id: cell

                            required property bool modelData

                            content: Loader {
                                active: cell.modelData

                                sourceComponent: CircularProgressIndicator {}
                            }
                        }
                    }
                }
            }
            blankRow: Component {
                DataRow {
                    id: blank

                    Accessible.ignored: true
                    onCheckBoxItemChanged: {
                        if (blank.checkBoxItem)
                            blank.checkBoxItem.Accessible.ignored = true;
                    }

                    // a row is as high as its cells
                    DataCell {
                        Accessible.ignored: true
                    }
                }
            }
            onPageChanged: firstRowIndex => root.pageChanged(firstRowIndex)
            onRowsPerPageSelected: rowsPerPage => root.rowsPerPageSelected(rowsPerPage)
        }
    }
}
