// SPDX-License-Identifier: BSD-3-Clause

// The scene text_selection/cupertino_handles_selection: handles_selection
// (HandlesScene.qml) on ios, where the field has cupertino_ui's handles
// (decision 0024): "ipsum" selected. The original selects it with a long press;
// here a long press puts the cursor, as UITextField does (decision 0024), so
// the scene selects it with a double tap, which gives the same selection and
// handles. The original is the same scene of tools/golden with its platform
// ios.
//
// Parts: handle_start and handle_end are the boxes of the drawn handles, the
// ball and the bar, the ball 16.7, native (decision 0024), where the
// original's is 12 (cupertino_ui: text_selection.dart:75-80), not turned; the
// original names no handle parts, so they are Qt's alone, and the scene's
// tolerance carries the larger balls. The handles have the cursor's color, the
// field's primary, as UIKit tints the handles and the caret alike (native,
// measured on iOS against UITextView), where the original's are
// CupertinoColors.systemBlue (cupertino_ui: theme.dart:23-35, colors.dart:
// 135-141); the same tolerance carries that color. selection is the painted
// highlight; input the field's line of text.

HandlesScene {
    id: scene

    selects: true
    doubleTap: true
    parts: ({
            handle_start: surface(scene.field.startHandleItem),
            handle_end: surface(scene.field.endHandleItem),
            selection: surface(scene.field.selectionItem),
            input: text(scene.field.inputItem)
        })
}
