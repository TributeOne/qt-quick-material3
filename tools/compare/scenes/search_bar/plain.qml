// SPDX-License-Identifier: BSD-3-Clause

// A search bar as wide as the scene with the hint "Search" and nothing in its slots, in the
// vertical middle. The parts as in hint.qml: container, input, hint.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: {
        const listed = {
            container: surface(bar.background),
            input: text(bar.inputItem),
            hint: text(bar.hintItem)
        };
        const caret = cursor(bar);
        if (caret !== null)
            listed.cursor = caret;
        return listed;
    }
    target: bar

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    SearchBar {
        id: bar

        anchors.alignWhenCentered: false
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        placeholderText: "Search"
    }
}
