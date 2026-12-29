// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// PaginatedDataTable: 53 rows that are sorted by a tap on a heading, are selected and are shown
// in pages of a size to choose; and one whose rows come only after a moment, with the first and
// last page a tap away.
Item {
    id: root

    readonly property var names: ["Alpha", "Beta", "Delta", "Gamma", "Omega"]
    // The numbers of the rows in the order that is shown, and those that are selected
    property var order: Array.from({
        length: 53
    }, (value, index) => index)
    property list<int> chosen: []

    function name(row: int): string {
        return root.names[row % 5] + " " + (row + 1);
    }

    function count(row: int): int {
        return (row * 37) % 100;
    }

    function sort(column: int, ascending: bool): void {
        table.sortColumnIndex = column;
        table.sortAscending = ascending;
        const key = column === 0 ? row => root.name(row) : row => root.count(row);
        root.order = root.order.slice().sort((a, b) => (key(a) < key(b) ? -1 : key(a) > key(b) ? 1 : a - b) * (ascending ? 1 : -1));
    }

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 0

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 0
                text: qsTr("Pages of many rows")
            }

            PaginatedDataTable {
                id: table

                objectName: "table"
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                Layout.topMargin: 8
                availableRowsPerPage: [5, 10, 20, 50]
                header: qsTr("Items")
                rowCount: 53
                rowsPerPage: 5
                rowsPerPageSelectable: true
                selectedRowCount: root.chosen.length

                actions: IconButton {
                    icon.name: "clear_all"
                    tooltip: qsTr("Select none")
                    onClicked: root.chosen = []
                }

                delegate: DataRow {
                    id: row

                    required property int index
                    readonly property int number: root.order[row.index]

                    selectable: true
                    selected: root.chosen.includes(row.number)
                    onToggled: selected => root.chosen = selected ? [...root.chosen, row.number] : root.chosen.filter(one => one !== row.number)

                    DataCell {
                        text: root.name(row.number)
                    }

                    DataCell {
                        text: root.count(row.number)
                    }
                }

                DataColumn {
                    label: qsTr("Name")
                    sortable: true
                    onSort: (columnIndex, ascending) => root.sort(columnIndex, ascending)
                }

                DataColumn {
                    label: qsTr("Count")
                    numeric: true
                    sortable: true
                    onSort: (columnIndex, ascending) => root.sort(columnIndex, ascending)
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 24
                text: qsTr("Rows that come later")
            }

            PaginatedDataTable {
                id: slow

                // The rows that have come: a second after their page was shown
                property int loaded: 5

                objectName: "slow"
                Layout.fillWidth: true
                Layout.leftMargin: 12
                Layout.rightMargin: 12
                Layout.topMargin: 8
                rowAvailable: index => index < slow.loaded
                rowCount: 18
                rowsPerPage: 5
                showEmptyRows: false
                showFirstLastButtons: true
                onPageChanged: loading.restart()

                delegate: DataRow {
                    id: line

                    required property int index

                    DataCell {
                        text: qsTr("Row %1").arg(line.index + 1)
                    }

                    DataCell {
                        text: root.count(line.index)
                    }
                }

                DataColumn {
                    label: qsTr("Name")
                }

                DataColumn {
                    label: qsTr("Count")
                    numeric: true
                }

                Timer {
                    id: loading

                    interval: 1000
                    onTriggered: {
                        slow.loaded = Math.max(slow.loaded, slow.firstRowIndex + slow.rowsPerPage);
                        slow.refresh();
                    }
                }
            }
        }
    }
}
