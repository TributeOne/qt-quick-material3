// SPDX-License-Identifier: BSD-3-Clause

// A grid with rounded corners and measures of its own; all columns share the room that is left.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    function box(checkBox: Item): Item {
        return ((checkBox as CheckBox)?.indicator as CheckBoxIndicator)?.boxItem ?? null;
    }

    parts: ({
            container: surface(table),
            heading_0: text(name.labelItem),
            heading_1: text(note.labelItem),
            cell_0_0: text(a0.labelItem),
            cell_0_1: text(a1.labelItem),
            cell_1_0: text(b0.labelItem),
            cell_1_1: text(b1.labelItem),
            check_0: surface(scene.box(alpha.checkBoxItem))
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

        border.color: table.Theme.colorScheme.primary
        border.radius: 12
        border.width: 2
        checkboxHorizontalMargin: 10
        columnSpacing: 24
        dataRowMaxHeight: 32
        dataRowMinHeight: 32
        headingRowHeight: 40
        horizontalMargin: 16
        DataColumn {
            id: name
            label: "Name"
        }
        DataColumn {
            id: note
            label: "Note"
        }
        DataRow {
            id: alpha
            selectable: true
            DataCell {
                id: a0
                text: "Alpha"
            }
            DataCell {
                id: a1
                text: "First"
            }
        }
        DataRow {
            selectable: true
            DataCell {
                id: b0
                text: "Beta"
            }
            DataCell {
                id: b1
                text: "Second"
            }
        }
    }
}
