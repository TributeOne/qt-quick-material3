// SPDX-License-Identifier: BSD-3-Clause

// The scene text_selection/magnifier: the field of handles_collapsed
// (HandlesScene.qml), the cursor's handle then dragged 48 px to the left with
// the finger held there, as the original does (tools/golden/lib/scenes/
// text_selection.dart, magnifier): pressed in the middle of the drawn drop and
// moved by 6 px at a time. The drag of a handle pressed on its drawn drop
// begins at kTouchSlop, after the third step (TextSelectionHandle.qml); the
// scene hands that start and the later steps to the field's handles once the
// handle is there, with no touch and no wall clock.
//
// Parts: container is the magnifier's lens without its shadow, handle the
// bounds of the painted drop (DropBounds.qml), input the field's line of text
// (HandlesScene.qml). lens_text is that line as the lens shows it, 1.25 times
// as large around the lens's middle and as wide as the lens: a text part, so
// that the magnified letters are checked by coverage and not pixel by pixel,
// as the input's are; their edges are Qt's, 1.25 times. The original's scene
// has no such part yet.
//
// The reference shows the tip of the handle in the lens. On Android the
// original's magnifier lies below the handles and does not show them
// (shouldDisplayHandlesInMagnifier, material_ui's magnifier.dart:44-45;
// framework widgets/text_selection.dart:1199-1203), as the port's does. That
// value is a static field, fixed by the platform under which a field first
// asks for it; a full run of the generator builds the text fields of iOS
// (tools/golden/lib/scenes/text_field.dart) before this scene, which would
// fix it to the iOS value, true. Read, not tried.

import QtQuick
import Material3

HandlesScene {
    id: scene

    // The middle of the drawn drop when the drag began, in the scene
    property point pressed

    function drag() {
        const handle = scene.field.startHandleItem;
        // the tap's handle comes after the tap's own work (TextSelectionHandles.qml)
        if (!handle) {
            Qt.callLater(scene.drag);
            return;
        }
        scene.pressed = handle.mapToItem(null, handle.width / 2, handle.height / 2);
        const handles = scene.field.selectionHandles;
        handles.dragStarted(true, Qt.point(scene.pressed.x - 18, scene.pressed.y));
        for (let step = 4; step <= 8; ++step)
            handles.dragMoved(true, Qt.point(scene.pressed.x - 6 * step, scene.pressed.y));
    }

    // The lens's box in the scene; its place is read for the binding
    function lensBox(lens: Item, moved: real): rect {
        const corner = lens.mapToItem(scene, 0, 0);
        return Qt.rect(corner.x, corner.y, lens.width, lens.height);
    }

    parts: ({
            container: surface((scene.field.selectionHandles.magnifier as TextMagnifier)?.lensItem ?? null),
            handle: surface(drop),
            input: text(scene.field.inputItem),
            lens_text: text(scene.field.selectionHandles.magnifier ? lensText : null)
        })

    Component.onCompleted: Qt.callLater(scene.drag)

    Item {
        id: lensText

        readonly property Item lens: (scene.field.selectionHandles.magnifier as TextMagnifier)?.lensItem ?? null
        readonly property Item line: scene.field.inputItem
        readonly property rect box: lensText.lens ? scene.lensBox(lensText.lens, lensText.lens.x + lensText.lens.y) : Qt.rect(0, 0, 0, 0)
        // magnifier.dart:375
        readonly property real magnification: 1.25

        x: lensText.box.x
        y: lensText.box.y + (lensText.box.height - lensText.line.height * lensText.magnification) / 2
        width: lensText.box.width
        height: lensText.line.height * lensText.magnification
        baselineOffset: lensText.line.baselineOffset * lensText.magnification
    }

    DropBounds {
        id: drop

        handle: scene.field.startHandleItem
        collapsed: true
    }
}
