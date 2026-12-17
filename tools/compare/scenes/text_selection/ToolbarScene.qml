// SPDX-License-Identifier: BSD-3-Clause

// The scenes text_selection/toolbar_* and desktop_toolbar: a text field with
// the text "Lorem ipsum dolor" and the style's selection controls, as wide as
// the scene less 40, centered (desktop_toolbar: 24 below the top). The
// original reaches the states with a touch or the mouse; the scene hands the
// same gestures to the field's handles when it completes, as HandlesScene.qml
// does, with no touch and no wall clock:
//   - collapsed: a tap at the end of "ipsum", then a tap on the cursor's
//     handle, which turns the toolbar on;
//   - selection: a long press on "ipsum", which shows the toolbar when the
//     finger is up;
//   - pointer: the word selected as a double click selects it, then a
//     secondary click on it, which opens the menu at the pointer.
//
// The original's harness holds "Clipboard text" on the clipboard but in
// toolbar_collapsed_empty_clipboard (tools/golden/lib/scenes/
// text_selection.dart, _scene), and Paste shows by that; the scene declares
// the same clipboard, which the capture program puts there (Scene.qml).
//
// Parts: container is the toolbar's Material, button_<n> the buttons that
// show, in their order, label_<n> their labels, overflow the "more" button,
// selection the highlight. input is the field's line of text, a text part,
// so that its letters are checked by coverage and not pixel by pixel
// (HandlesScene.qml).

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // What the capture program puts on the clipboard; empty: nothing
    property string clipboard: "Clipboard text"
    // "collapsed", "selection" or "pointer"
    property string gesture: "collapsed"
    // How many buttons show
    property int buttonCount: 0
    // Whether the toolbar offers Share, as the original's always does on
    // android (Theme.selectionShare)
    property bool share: false
    property bool atTop: false
    readonly property alias field: field
    readonly property TextSelectionToolbar toolbar: field.selectionHandles.toolbar as TextSelectionToolbar
    readonly property DesktopTextSelectionToolbar menu: field.selectionHandles.toolbar as DesktopTextSelectionToolbar

    // "ipsum"
    readonly property int wordStart: 6
    readonly property int wordEnd: 11

    // The parts of the toolbar or the menu
    parts: {
        const parts = {
            container: surface(scene.toolbar?.containerItem ?? scene.menu?.containerItem ?? null),
            input: text(field.inputItem)
        };
        // read for the binding: the buttons follow the clipboard, which the program sets after
        // the scene is created
        const count = Math.min(scene.buttonCount, field.selectionHandles.labels.length);
        for (let i = 0; i < count; ++i) {
            const button = scene.toolbar?.buttonAt(i) ?? scene.menu?.buttonAt(i) ?? null;
            parts["button_" + i] = surface(button);
            parts["label_" + i] = text(button?.labelItem ?? null);
        }
        if (scene.toolbar?.overflowItem)
            parts.overflow = surface(scene.toolbar.overflowItem);
        if (scene.gesture !== "collapsed")
            parts.selection = surface(field.selectionItem);
        return parts;
    }
    target: field

    Component.onCompleted: {
        field.forceActiveFocus();
        const input = field.inputItem;
        const handles = field.selectionHandles;
        const start = field.positionToRectangle(scene.wordStart).x;
        const end = field.positionToRectangle(scene.wordEnd).x;
        const middle = Qt.point(input.x + (start + end) / 2, input.y + input.height / 2);
        if (scene.gesture === "selection") {
            handles.longPressed(middle);
            handles.released();
        } else if (scene.gesture === "pointer") {
            field.select(scene.wordStart, scene.wordEnd);
            // the middle of the selected word's box, where the original clicks
            // (_wordCenter)
            const box = field.selectionItem;
            handles.secondaryClicked(Qt.point(middle.x, box.y + box.height / 2));
        } else {
            field.cursorPosition = scene.wordEnd;
            handles.tapped(Qt.point(input.x + end, input.y + input.height / 2), 1);
            // after the tap's own work (TextSelectionHandles.qml)
            Qt.callLater(handles.handleTapped);
        }
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    TextField {
        id: field

        anchors.alignWhenCentered: false
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: scene.atTop ? undefined : parent.verticalCenter
        y: 24
        width: scene.width - 40
        text: "Lorem ipsum dolor"
        Theme.selectionControls: Theme.StyleControls
        Theme.selectionShare: scene.share
    }
}
