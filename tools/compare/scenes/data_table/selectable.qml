// SPDX-License-Identifier: BSD-3-Clause

// Rows that can be selected, one that cannot, and the check boxes. The row Alpha is hovered,
// focused or pressed.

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
            heading_1: text(count.labelItem),
            cell_0_0: text(a0.labelItem),
            cell_0_1: text(a1.labelItem),
            cell_1_0: text(b0.labelItem),
            cell_1_1: text(b1.labelItem),
            cell_2_0: text(c0.labelItem),
            cell_2_1: text(c1.labelItem),
            cell_3_0: text(d0.labelItem),
            cell_3_1: text(d1.labelItem),
            check_all: surface(scene.box(table.headingCheckBoxItem)),
            check_0: surface(scene.box(alpha.checkBoxItem)),
            check_1: surface(scene.box(beta.checkBoxItem)),
            check_2: surface(scene.box(gamma.checkBoxItem))
        })
    pressPoint: Qt.point(8, 10)
    target: sceneState === "focused" ? alpha.buttonItem : a0.labelItem

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    DataTable {
        id: table

        x: 8
        y: 8
        width: parent.width - 16

        DataColumn {
            id: name
            label: "Name"
        }
        DataColumn {
            id: count
            label: "Count"
            numeric: true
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
                text: "12"
            }
        }
        DataRow {
            id: beta
            selectable: true
            selected: true
            DataCell {
                id: b0
                text: "Beta"
            }
            DataCell {
                id: b1
                text: "3"
            }
        }
        DataRow {
            id: gamma
            DataCell {
                id: c0
                text: "Gamma"
            }
            DataCell {
                id: c1
                text: "4567"
            }
        }
        DataRow {
            selectable: true
            selected: true
            DataCell {
                id: d0
                text: "Delta"
            }
            DataCell {
                id: d1
                text: "89"
            }
        }
    }
}
