// SPDX-License-Identifier: BSD-3-Clause

// A search bar as wide as the scene with the text "Input text", an IconButton with menu as
// leading and two with close and more_vert as trailing, in the vertical middle. The part
// container is the bar's background, input the editable line, leading, trailing_0 and
// trailing_1 the squares of the three icons, selection the painted selection. Focused, the
// platforms differ as in a text field: macos selects the whole text, which is the part
// selection, ios puts the cursor at the end and has no such part. The painted cursor is the part
// cursor.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: {
        const listed = {
            container: surface(bar.background),
            input: text(bar.inputItem),
            leading: icon(menu.iconItem),
            trailing_0: icon(close.iconItem),
            trailing_1: icon(more.iconItem)
        };
        if (scene.sceneState === "focused" && scene.platform === "macos")
            listed.selection = surface(bar.selectionItem);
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
        text: "Input text"

        leading: IconButton {
            id: menu

            icon.name: "menu"
        }
        trailing: [
            IconButton {
                id: close

                icon.name: "close"
            },
            IconButton {
                id: more

                icon.name: "more_vert"
            }
        ]
    }
}
