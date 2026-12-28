// SPDX-License-Identifier: BSD-3-Clause

// Less room than the texts want: they wrap, and the rows grow with them.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(table),
            heading_0: text(name.labelItem),
            heading_1: text(note.labelItem),
            cell_0_0: text(a0.labelItem),
            cell_0_1: text(a1.labelItem),
            cell_1_0: text(b0.labelItem),
            cell_1_1: text(b1.labelItem)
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

        dataRowMaxHeight: Infinity
        DataColumn {
            id: name
            label: "Name"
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
                text: "A note that is too long for one line of the table"
            }
        }
        DataRow {
            DataCell {
                id: b0
                text: "Beta, which has two words more"
            }
            DataCell {
                id: b1
                text: "Second"
            }
        }
    }
}
