// SPDX-License-Identifier: BSD-3-Clause

// A menu with a largest height after an "f" was typed: the entry that has it is highlighted and at
// the upper edge, as far as the list goes. insert() as in the scene filtered.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // entryAt() tells nobody of the entries that are made when the menu opens; count does
    readonly property bool made: dropdown.menu.count > 6
    readonly property DropdownMenuItem found: scene.made ? dropdown.entryAt(5) as DropdownMenuItem : null
    readonly property DropdownMenuItem next: scene.made ? dropdown.entryAt(6) as DropdownMenuItem : null

    parts: ({
            container: surface(dropdown.fieldItem.background),
            input: text(dropdown.fieldItem.inputItem),
            menu: surface(dropdown.menu.background),
            item_5: surface(scene.found),
            label_5: text(scene.found?.labelItem ?? null),
            label_6: text(scene.next?.labelItem ?? null)
        })
    target: dropdown.fieldItem

    Component.onCompleted: {
        dropdown.forceActiveFocus();
        dropdown.fieldItem.insert(0, "f");
        dropdown.fieldItem.cursorPosition = 1;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    DropdownMenu {
        id: dropdown

        x: 16
        y: 16
        labelText: "Label"
        menuHeight: 150
        requestFocusOnTap: true

        DropdownMenuEntry {
            label: "Item a"
        }

        DropdownMenuEntry {
            label: "Item b"
        }

        DropdownMenuEntry {
            label: "Item c"
        }

        DropdownMenuEntry {
            label: "Item d"
        }

        DropdownMenuEntry {
            label: "Item e"
        }

        DropdownMenuEntry {
            label: "Item f"
        }

        DropdownMenuEntry {
            label: "Item g"
        }

        DropdownMenuEntry {
            label: "Item h"
        }
    }
}
