// SPDX-License-Identifier: BSD-3-Clause

// The scenes text_selection/handles_*: a text field of 280 with the text
// "Lorem ipsum dolor", centered, with the style's selection controls. The
// original reaches the state with a touch: a tap at the end of "ipsum" for
// handles_collapsed, a long press on "ipsum" for handles_selection. The scene
// hands the same gesture to the field's handles when it completes, after the
// focus and, for the tap, the cursor that Qt's own release would give
// (TextSelectionHandles.qml): no touch and no wall clock. The long press ends
// with its release, as the original's does, which takes its magnifier away.
//
// The parts handle, handle_start and handle_end are the bounds of the painted
// drop (DropBounds.qml), selection the painted highlight. input is the field's
// line of text, a text part as in text_field/*, so that its letters are
// checked by coverage and not pixel by pixel: Qt draws them with its subpixel
// edges and puts the letter spacing after each glyph (TextField.qml). The
// original's scenes have no such part; a part of Qt's alone passes.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the word is selected; else the cursor is at its end
    property bool selects: false
    // Whether the word is selected by a double tap instead of a long press: on iOS a long press in
    // a field that can be edited puts the cursor, as UITextField does (decision 0024), where the
    // original selects the word; a double tap selects it there with the same handles
    property bool doubleTap: false
    readonly property alias field: field

    // "ipsum"
    readonly property int wordStart: 6
    readonly property int wordEnd: 11

    target: field

    Component.onCompleted: {
        field.forceActiveFocus();
        const input = field.inputItem;
        if (scene.selects) {
            const start = field.positionToRectangle(scene.wordStart).x;
            const end = field.positionToRectangle(scene.wordEnd).x;
            const handles = field.selectionHandles;
            const middle = Qt.point(input.x + (start + end) / 2, input.y + input.height / 2);
            if (scene.doubleTap) {
                // the word and its toolbar after Qt's own release (TextSelectionHandles.qml),
                // and the toolbar put away after it
                handles.tapped(middle, 2);
            } else {
                handles.longPressed(middle);
                // the finger up: the magnifier of the long press goes, the toolbar comes, and is
                // put away after it (TextSelectionHandles.qml)
                handles.released();
            }
            Qt.callLater(handles.dismiss);
        } else {
            field.cursorPosition = scene.wordEnd;
            const place = field.positionToRectangle(scene.wordEnd).x;
            field.selectionHandles.tapped(Qt.point(input.x + place, input.y + input.height / 2), 1);
        }
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    TextField {
        id: field

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 280
        text: "Lorem ipsum dolor"
        Theme.selectionControls: Theme.StyleControls
    }
}
