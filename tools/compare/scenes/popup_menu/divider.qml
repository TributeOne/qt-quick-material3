// SPDX-License-Identifier: BSD-3-Clause

// A popup menu button with its default icon at the top left of the scene,
// 16 from both edges, and its menu of three entries with a separator before
// the third, which is disabled. The scene opens the menu when it is created;
// it is captured settled.
//
// The part button is the button, container the background of the menu.
// item_0 to item_2 are the three entries and label_0 to label_2 their lines;
// divider is the painted line inside the separator's larger box. The entries
// and the separator are the children of the button and are named here by
// their ids. In the menu the separator counts as an entry: it is itemAt(2),
// and the third entry is itemAt(3).

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            button: surface(button.background),
            container: surface(button.menu?.background ?? null),
            item_0: surface(item0),
            label_0: text(item0.labelItem),
            item_1: surface(item1),
            label_1: text(item1.labelItem),
            item_2: surface(item2),
            label_2: text(item2.labelItem),
            divider: surface(separator.dividerItem)
        })

    Component.onCompleted: button.showButtonMenu()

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

        MenuSeparator {
            id: separator
        }

        MenuItem {
            id: item2

            enabled: false
            text: "Item 3"
        }
    }
}
