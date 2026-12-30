// SPDX-License-Identifier: BSD-3-Clause

// What a "g" leaves of the menu, with the first entry highlighted. The program has no keys: insert() of a
// TextInput tells of an edit as a key does (Qt 6.11.3: qquicktextinput.cpp, finishChange()).

import QtQuick
import Material3

DropdownScene {
    id: scene

    menu.enableFilter: true
    menu.requestFocusOnTap: true
    shown: 2
    showsCursor: true
    showsInput: true

    Component.onCompleted: {
        scene.menu.forceActiveFocus();
        scene.menu.fieldItem.insert(0, "g");
        scene.menu.fieldItem.cursorPosition = 1;
    }

    DropdownMenuEntry {
        label: "Blue"
    }

    DropdownMenuEntry {
        label: "Pink"
    }

    DropdownMenuEntry {
        label: "Green"
    }

    DropdownMenuEntry {
        label: "Gray"
        enabled: false
    }
}
