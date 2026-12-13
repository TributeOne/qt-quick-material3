// SPDX-License-Identifier: BSD-3-Clause

// A field with a label and an underline that is as high as its three lines. Focused, it shows
// the selection it has, from the first line into the third: the tab key selects nothing in a
// field of several lines.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: {
        const listed = {
            container: surface(field.background),
            label: text(field.labelItem),
            input: text(field.inputItem)
        };
        if (scene.sceneState === "focused")
            listed.selection = surface(field.selectionItem);
        return listed;
    }
    target: field

    Component.onCompleted: field.editor.select(6, 26)

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    MultilineTextField {
        id: field

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 280
        labelText: "Label"
        maxLines: 4
        text: "Input text\nthat goes on\nto a third line"
    }
}
