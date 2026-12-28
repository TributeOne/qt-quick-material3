// SPDX-License-Identifier: BSD-3-Clause

// Headings in other places than the start, and columns with widths of their own.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(table),
            heading_0: text(start.labelItem),
            heading_1: text(center.labelItem),
            heading_2: text(end.labelItem),
            heading_3: text(even.labelItem),
            arrow: icon((center.arrowItem as SortArrow)?.glyphItem),
            cell_0_0: text(a.labelItem),
            cell_0_1: text(b.labelItem),
            cell_0_2: text(c.labelItem),
            cell_0_3: text(d.labelItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    DataTable {
        id: table

        x: 8
        y: 8
        width: parent.width - 16

        columnSpacing: 16
        sortAscending: false
        sortColumnIndex: 1
        DataColumn {
            id: start
            columnWidth: TableColumnWidths.fixed(110)
            label: "Start"
            sortable: true
        }
        DataColumn {
            id: center
            columnWidth: TableColumnWidths.fraction(0.25)
            headingRowAlignment: DataColumn.Center
            label: "Center"
            sortable: true
        }
        DataColumn {
            id: end
            columnWidth: TableColumnWidths.max(TableColumnWidths.intrinsic(), TableColumnWidths.fixed(90))
            headingRowAlignment: DataColumn.End
            label: "End"
        }
        DataColumn {
            id: even
            columnWidth: TableColumnWidths.flex()
            headingRowAlignment: DataColumn.SpaceEvenly
            label: "Even"
            numeric: true
            sortable: true
        }
        DataRow {
            DataCell {
                id: a
                text: "a"
            }
            DataCell {
                id: b
                text: "b"
            }
            DataCell {
                id: c
                text: "c"
            }
            DataCell {
                id: d
                text: "d"
            }
        }
    }
}
