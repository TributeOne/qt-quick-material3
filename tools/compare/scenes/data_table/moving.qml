// SPDX-License-Identifier: BSD-3-Clause

// The arrow 75 ms after the column was sorted (appearing) or its order was turned (turning).

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property bool turns: scene.sceneState.startsWith("turning")

    parts: ({
            container: surface(table),
            heading_0: text(name.labelItem),
            cell_0_0: text(a0.labelItem),
            arrow: icon((name.arrowItem as SortArrow)?.glyphItem)
        })

    Component.onCompleted: {
        // what is shown before the change, and then the change, without a frame in between
        table.ensurePolished();
        if (scene.turns)
            table.sortAscending = false;
        else
            table.sortColumnIndex = 0;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    DataTable {
        id: table

        x: 8
        y: 8
        sortColumnIndex: scene.turns ? 0 : -1
        width: parent.width - 16

        DataColumn {
            id: name
            label: "Name"
            sortable: true
        }
        DataRow {
            DataCell {
                id: a0
                text: "Alpha"
            }
        }
    }
}
