// SPDX-License-Identifier: BSD-3-Clause

// The scenes multiline_text_field/page*: an outlined field that fills a height of its own, its
// text at the top, with a hint and without a label. Parts as in TextFieldScene.qml; input is the
// part of the text that shows, hint the hint's line.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Not "text": that is the function of the scene that makes a text part.
    property alias fieldText: field.text

    parts: {
        const listed = {
            container: surface(field.background),
            input: text(field.inputItem)
        };
        if (field.length === 0)
            listed.hint = text(field.hintItem);
        if (scene.sceneState === "error")
            listed.supporting = text(field.supportingItem);
        return listed;
    }
    target: field

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    MultilineTextField {
        id: field

        anchors.centerIn: parent
        width: 280
        height: 180
        border: TextField.Outline
        placeholderText: "One thought per line"
        errorText: scene.sceneState === "error" ? "Error text" : ""
    }
}
