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
// text. lens_text is that line as the lens shows it: at the size it has
// (magnificationScale 1, cupertino_ui: magnifier.dart:274), as wide as the lens
// and moved by as much as the lens's middle lies from its focal point. A text
// part, so that the letters in the lens are checked by coverage and not pixel
// by pixel, as the input's are.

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

    // The lens's corner in the scene; its place is read for the binding
    function lensCorner(lens: Item, moved: real): point {
        return lens.mapToItem(scene, 0, 0);
    }

    // How far the middle of the lens's box lies from its focal point in the scene; the places
    // are read for the binding
    function lensShift(magnifier: CupertinoTextMagnifier, moved: real): real {
        const middle = magnifier.lensItem.mapToItem(scene, 0, magnifier.lensItem.height / 2);
        const focal = magnifier.parent.mapToItem(scene, magnifier.focalPoint);
        return middle.y - focal.y;
    }

    parts: ({
            container: surface((scene.field.selectionHandles.magnifier as CupertinoTextMagnifier)?.lensItem ?? null),
            input: text(scene.field.inputItem),
            lens_text: text(scene.field.selectionHandles.magnifier ? lensText : null)
        })

    Component.onCompleted: Qt.callLater(scene.drag)

    Item {
        id: lensText

        readonly property CupertinoTextMagnifier magnifier: scene.field.selectionHandles.magnifier as CupertinoTextMagnifier
        readonly property Item lens: lensText.magnifier?.lensItem ?? null
        readonly property Item line: scene.field.inputItem
        readonly property real moved: lensText.lens ? lensText.magnifier.x + lensText.magnifier.y + lensText.lens.x + lensText.lens.y + lensText.magnifier.focalPoint.x + lensText.magnifier.focalPoint.y : 0

        x: lensText.lens ? scene.lensCorner(lensText.lens, lensText.moved).x : 0
        y: lensText.lens ? lensText.line.mapToItem(scene, 0, 0).y + scene.lensShift(lensText.magnifier, lensText.moved) : 0
        width: lensText.lens?.width ?? 0
        height: lensText.line.height
        baselineOffset: lensText.line.baselineOffset
    }
}
