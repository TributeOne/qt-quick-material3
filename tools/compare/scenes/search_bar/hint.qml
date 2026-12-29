// SPDX-License-Identifier: BSD-3-Clause

// A search bar as wide as the scene with the hint "Search" and a search icon as leading, in the
// vertical middle. The part container is the bar's background, input the editable line, hint
// the line of the hint, leading the square of the icon, cursor the cursor where one is painted.
// States: hovered, focused and the press are driven by the program on the bar; disabled switches
// it off.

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
        enabled: scene.sceneState !== "disabled"
        placeholderText: "Search"

        leading: Icon {
            id: search

            name: "search"
        }
    }
}
