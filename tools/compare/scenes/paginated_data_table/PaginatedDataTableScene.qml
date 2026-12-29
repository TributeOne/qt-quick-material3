// SPDX-License-Identifier: BSD-3-Clause

// A PaginatedDataTable of eight rows, three on a page, as wide as the scene. What the scenes show
// of it they say with parts.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias table: table
    property int selectedRow: -1
    property bool selectable: false
    property bool everything: false

    readonly property var names: ["Alpha", "Beta", "Gamma", "Delta", "Epsilon", "Zeta", "Eta", "Theta"]
    readonly property PaginatedTableHeader heading: table.headerItem
    readonly property PaginatedTableFooter footer: table.footerItem
    readonly property list<DataRow> rows: table.tableItem.children.filter(child => child instanceof DataRow)

    function cell(row: int, column: int): Item {
        return (scene.rows[row].children.filter(child => child instanceof DataCell)[column] as DataCell).labelItem;
    }

    function button(item: Item): Item {
        return (item as IconButton).iconItem;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    PaginatedDataTable {
        id: table

        width: parent.width
        rowCount: 8
        rowsPerPage: 3
        availableRowsPerPage: [3, 5, 10]
        rowsPerPageSelectable: scene.everything
        showFirstLastButtons: scene.everything

        delegate: DataRow {
            id: row

            required property int index

            selectable: scene.selectable
            selected: row.index === scene.selectedRow

            DataCell {
                text: scene.names[row.index]
            }

            DataCell {
                text: (row.index + 1) * 12
            }
        }

        DataColumn {
            label: "Name"
        }

        DataColumn {
            label: "Count"
            numeric: true
        }
    }
}
