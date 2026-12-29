// SPDX-License-Identifier: BSD-3-Clause

// A horizontal list, with its handles at the bottom of the rows.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    function rowParts() {
        const found = {};
        for (let i = 0; i < 3; ++i) {
            const row = list.itemAtIndex(i) as ReorderableListViewRow;
            found["row_" + i] = surface(row);
            found["text_" + i] = text(row.textItem);
            const handle = list.handleAt(i) as ReorderableListHandle;
            if (handle)
                found["handle_" + i] = icon(handle.iconItem);
        }
        return found;
    }

    Component.onCompleted: {
        // the rows, and then their handles
        list.forceLayout();
        list.reorderArea.ensurePolished();
        scene.parts = scene.rowParts();
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ReorderableListView {
        id: list

        anchors.fill: parent
        orientation: ListView.Horizontal
        model: 3

        delegate: ReorderableListViewRow {}
    }
}
