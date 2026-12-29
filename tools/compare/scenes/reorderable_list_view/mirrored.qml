// SPDX-License-Identifier: BSD-3-Clause

// The same right to left.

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
        return found;
    }

    LayoutMirroring.enabled: true
    LayoutMirroring.childrenInherit: true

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
        model: 4

        delegate: ReorderableListViewRow {}
    }
}
