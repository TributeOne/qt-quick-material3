// SPDX-License-Identifier: BSD-3-Clause

// The bar of hint.qml pressed in the padding above the text's line, 6 below the bar's top in its
// middle, where the press is the ink's and not the text's. The parts as in hint.qml.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: {
        const listed = {
            container: surface(bar.background),
            input: text(bar.inputItem),
            hint: text(bar.hintItem),
            leading: icon(search)
        };
        const caret = cursor(bar);
        if (caret !== null)
            listed.cursor = caret;
        return listed;
    }
    pressPoint: Qt.point(200, 6)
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

        leading: Icon {
            id: search

            name: "search"
        }
    }
}
