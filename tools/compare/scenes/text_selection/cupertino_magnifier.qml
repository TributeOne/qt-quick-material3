// SPDX-License-Identifier: BSD-3-Clause

// The scene text_selection/cupertino_magnifier: magnifier.qml on ios, where
// the field has cupertino_ui's magnifier (decision 0024): the cursor's handle,
// drawn as nothing on ios but there, pressed in its middle and dragged 48 px to
// the left in steps of 6 with the finger held there. On ios the drag begins
// with the press (TextSelectionHandle.qml). The lens comes in 150 ms
// (cupertino_ui: magnifier.dart:329); the scene is taken after that. The
// original is the same scene of tools/golden with its platform ios.
//
// Parts: container is the lens without its shadow, input the field's line of
// text.

import QtQuick
import Material3

HandlesScene {
    id: scene

    function drag() {
        const handle = scene.field.startHandleItem;
        // the tap's handle comes after the tap's own work (TextSelectionHandles.qml)
        if (!handle) {
            Qt.callLater(scene.drag);
            return;
        }
        const pressed = handle.mapToItem(null, handle.width / 2, handle.height / 2);
        const handles = scene.field.selectionHandles;
        handles.dragStarted(true, pressed);
        for (let step = 1; step <= 8; ++step)
            handles.dragMoved(true, Qt.point(pressed.x - 6 * step, pressed.y));
    }

    parts: ({
            container: surface((scene.field.selectionHandles.magnifier as CupertinoTextMagnifier)?.lensItem ?? null),
            input: text(scene.field.inputItem)
        })

    Component.onCompleted: Qt.callLater(scene.drag)
}
