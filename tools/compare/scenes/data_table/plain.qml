// SPDX-License-Identifier: BSD-3-Clause

// A table with a sorted column, a placeholder and two edit icons, as wide as it wants.
// tools/golden/lib/scenes/data_table.dart says what the parts are.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(table),
            heading_0: text(name.labelItem),
            heading_1: text(count.labelItem),
            heading_2: text(note.labelItem),
            arrow: icon((name.arrowItem as SortArrow)?.glyphItem),
            cell_0_0: text(a0.labelItem),
            cell_0_1: text(a1.labelItem),
            cell_0_2: text(a2.labelItem),
            cell_1_0: text(b0.labelItem),
            cell_1_1: text(b1.labelItem),
            cell_1_2: text(b2.labelItem),
            cell_2_0: text(c0.labelItem),
            cell_2_1: text(c1.labelItem),
            cell_2_2: text(c2.labelItem),
            edit_0: icon(b0.editIconItem),
            edit_1: icon(b1.editIconItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    DataTable {
        id: table

        x: 8
        y: 8

        sortColumnIndex: 0
        DataColumn {
            id: name
            label: "Name"
            sortable: true
        }
        DataColumn {
            id: count
            label: "Count"
            numeric: true
            sortable: true
        }
        DataColumn {
            id: note
            label: "Note"
        }
        DataRow {
            DataCell {
                id: a0
                text: "Alpha"
            }
            DataCell {
                id: a1
                text: "12"
            }
            DataCell {
                id: a2
                text: "First"
            }
        }
        DataRow {
            DataCell {
                id: b0
                text: "Beta"
                showEditIcon: true
            }
            DataCell {
                id: b1
                text: "3"
                showEditIcon: true
            }
            DataCell {
                id: b2
                text: "None"
                placeholder: true
            }
        }
        DataRow {
            DataCell {
                id: c0
                text: "Gamma"
            }
            DataCell {
                id: c1
                text: "4567"
            }
            DataCell {
                id: c2
                text: "Third"
            }
        }
    }
}
