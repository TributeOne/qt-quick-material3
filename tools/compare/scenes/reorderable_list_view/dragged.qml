// SPDX-License-Identifier: BSD-3-Clause

// The second row is held 110 pixels below its place, and the rows have made room.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    function rowParts() {
        const found = {};
        for (let i = 0; i < 4; ++i) {
            const row = list.itemAtIndex(i) as ReorderableListViewRow;
            found["row_" + i] = surface(row);
            found["text_" + i] = text(row.textItem);
            const handle = list.handleAt(i) as ReorderableListHandle;
            if (handle)
                found["handle_" + i] = icon(handle.iconItem);
        }
        found.proxy = surface(list.proxyItem);
        return found;
    }

    Component.onCompleted: {
        // the rows, and then their handles
        list.forceLayout();
        list.reorderArea.ensurePolished();
        list.reorderArea.dragBy(1, Qt.point(0, 110));
        scene.parts = scene.rowParts();
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ReorderableListView {
        id: list

        anchors.fill: parent
        model: 4

        delegate: ReorderableListViewRow {}
    }
}
