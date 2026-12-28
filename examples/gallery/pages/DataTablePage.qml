// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// DataTable: rows that can be selected, from a model that a tap on a heading sorts; cells that
// take a tap themselves, one of them to give what is missing; and a grid with colors and column
// widths of its own. Each fills the page and scrolls sideways where the page is narrower than it.
Item {
    id: root

    component Sideways: Flickable {
        id: sideways

        Layout.fillWidth: true
        Layout.topMargin: 8
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        contentHeight: contentItem.childrenRect.height
        contentWidth: contentItem.childrenRect.width
        implicitHeight: contentHeight
    }

    ListModel {
        id: rows

        function sortBy(column: int, ascending: bool) {
            const role = ["name", "count", "size"][column];
            const sorted = [];
            for (let i = 0; i < rows.count; ++i) {
                const row = rows.get(i);
                sorted.push({
                    name: row.name,
                    count: row.count,
                    size: row.size,
                    chosen: row.chosen
                });
            }
            sorted.sort((a, b) => (a[role] < b[role] ? -1 : a[role] > b[role] ? 1 : 0) * (ascending ? 1 : -1));
            sorted.forEach((row, index) => rows.set(index, row));
        }

        ListElement {
            name: "Alpha"
            count: 12
            size: 340
            chosen: false
        }

        ListElement {
            name: "Beta"
            count: 3
            size: 1200
            chosen: true
        }

        ListElement {
            name: "Delta"
            count: 89
            size: 75
            chosen: false
        }

        ListElement {
            name: "Gamma"
            count: 45
            size: 610
            chosen: false
        }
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
                text: qsTr("Sorted and selected")
            }

            Sideways {
                id: first

                DataTable {
                    id: selectable

                    objectName: "selectable"
                    width: Math.max(implicitWidth, first.width)
                    sortColumnIndex: 0

                    DataColumn {
                        label: qsTr("Name")
                        sortable: true
                        onSort: (columnIndex, ascending) => root.sort(columnIndex, ascending)
                    }

                    DataColumn {
                        label: qsTr("Count")
                        numeric: true
                        sortable: true
                        tooltip: qsTr("How many there are")
                        onSort: (columnIndex, ascending) => root.sort(columnIndex, ascending)
                    }

                    DataColumn {
                        label: qsTr("Size")
                        numeric: true
                        sortable: true
                        onSort: (columnIndex, ascending) => root.sort(columnIndex, ascending)
                    }

                    Repeater {
                        model: rows

                        DataRow {
                            id: row

                            required property string name
                            required property int count
                            required property int size
                            required property bool chosen
                            required property int index

                            selectable: true
                            selected: row.chosen
                            onToggled: selected => rows.setProperty(row.index, "chosen", selected)

                            DataCell {
                                text: row.name
                            }

                            DataCell {
                                text: row.count
                            }

                            DataCell {
                                text: row.size
                            }
                        }
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 24
                text: qsTr("Cells that take a tap")
            }

            Sideways {
                id: second

                DataTable {
                    objectName: "cells"
                    width: Math.max(implicitWidth, second.width)

                    DataColumn {
                        label: qsTr("Name")
                    }

                    DataColumn {
                        label: qsTr("Note")
                    }

                    DataRow {
                        DataCell {
                            text: qsTr("Alpha")
                        }

                        DataCell {
                            id: note

                            property bool given: false

                            placeholder: !note.given
                            showEditIcon: true
                            text: note.given ? qsTr("A note") : qsTr("Tap to add")
                            onTapped: note.given = !note.given
                        }
                    }

                    DataRow {
                        DataCell {
                            text: qsTr("Beta")
                        }

                        DataCell {
                            content: Switch {}
                        }
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 24
                text: qsTr("A grid")
            }

            DataTable {
                id: grid

                objectName: "grid"
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 8
                border.color: grid.Theme.colorScheme.outline
                border.radius: 12
                border.width: 1
                columnSpacing: 24
                dataRowMaxHeight: Infinity
                horizontalMargin: 16

                DataColumn {
                    columnWidth: TableColumnWidths.fixed(96)
                    label: qsTr("Day")
                }

                DataColumn {
                    columnWidth: TableColumnWidths.flex()
                    headingRowAlignment: DataColumn.Center
                    label: qsTr("Plan")
                }

                DataRow {
                    color.base: grid.Theme.colorScheme.surfaceContainer

                    DataCell {
                        text: qsTr("Monday")
                    }

                    DataCell {
                        text: qsTr("The rows grow with a text that needs more than one line, as this one does on a narrow page.")
                    }
                }

                DataRow {
                    DataCell {
                        text: qsTr("Tuesday")
                    }

                    DataCell {
                        text: qsTr("Nothing yet")
                    }
                }
            }
        }
    }

    function sort(column: int, ascending: bool): void {
        selectable.sortColumnIndex = column;
        selectable.sortAscending = ascending;
        rows.sortBy(column, ascending);
    }
}
