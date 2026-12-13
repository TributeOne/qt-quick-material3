// SPDX-License-Identifier: BSD-3-Clause

// A popup menu button with its default icon at the top left of the scene,
// 16 from both edges, and its menu of three entries, the third disabled.
//
// The part button is the button, container the background of the menu.
// item_0 to item_2 are the entries and label_0 to label_2 their lines. The
// entries are the children of the button and are named here by their ids:
// they are the menu's itemAt(0) to itemAt(2).
//
// States: enabled is the closed button and lists the button alone. For
// every other state the scene opens the menu when it is created. open is
// the settled menu; item_hovered is the settled menu with the mouse pointer
// on the second entry, which the program moves there. open-0050, open-0100,
// open-0150 and open-0250 are time points of the opening and list the
// button and the container alone: the menu's background as it has grown by
// then.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property bool settledOpen: scene.sceneState === "open" || scene.sceneState === "item_hovered"

    parts: scene.sceneState === "enabled" ? ({
            button: surface(button.background)
        }) : scene.settledOpen ? ({
            button: surface(button.background),
            container: surface(button.menu?.background ?? null),
            item_0: surface(item0),
            label_0: text(item0.labelItem),
            item_1: surface(item1),
            label_1: text(item1.labelItem),
            item_2: surface(item2),
            label_2: text(item2.labelItem)
        }) : ({
            button: surface(button.background),
            container: surface(button.menu?.background ?? null)
        })
    pointerTarget: scene.sceneState === "item_hovered" ? item1 : null

    Component.onCompleted: {
        if (scene.sceneState !== "enabled")
            button.showButtonMenu();
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    PopupMenuButton {
        id: button

        x: 16
        y: 16

        MenuItem {
            id: item0

            text: "Item 1"
        }

        MenuItem {
            id: item1

            text: "Item 2"
        }

        MenuItem {
            id: item2

            enabled: false
            text: "Item 3"
        }
    }
}
