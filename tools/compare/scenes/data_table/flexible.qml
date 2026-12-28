// SPDX-License-Identifier: BSD-3-Clause

// A single column of texts, which gets the room that is left, thick dividers with one at the bottom,
// and colors of rows.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(table),
            heading_0: text(count.labelItem),
            heading_1: text(name.labelItem),
            heading_2: text(size.labelItem),
            cell_0_0: text(a0.labelItem),
            cell_0_1: text(a1.labelItem),
            cell_0_2: text(a2.labelItem),
            cell_1_0: text(b0.labelItem),
            cell_1_1: text(b1.labelItem),
            cell_1_2: text(b2.labelItem),
            cell_2_0: text(c0.labelItem),
            cell_2_1: text(c1.labelItem),
            cell_2_2: text(c2.labelItem)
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

        dataRowColor.base: table.Theme.colorScheme.surfaceContainerLow
        dividerThickness: 2
        headingRowColor.base: table.Theme.colorScheme.surfaceContainerHigh
        showBottomBorder: true
        DataColumn {
            id: count
            label: "Count"
            numeric: true
        }
        DataColumn {
            id: name
            label: "Name"
        }
        DataColumn {
            id: size
            label: "Size"
            numeric: true
        }
        DataRow {
            DataCell {
                id: a0
                text: "12"
            }
            DataCell {
                id: a1
                text: "Alpha"
            }
            DataCell {
                id: a2
                text: "1"
            }
        }
        DataRow {
            color.base: table.Theme.colorScheme.primaryContainer
            DataCell {
                id: b0
                text: "3"
            }
            DataCell {
                id: b1
                text: "Beta"
            }
            DataCell {
                id: b2
                text: "2"
            }
        }
        DataRow {
            DataCell {
                id: c0
                text: "4567"
            }
            DataCell {
                id: c1
                text: "Gamma"
            }
            DataCell {
                id: c2
                text: "3"
            }
        }
    }
}
