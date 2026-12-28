// SPDX-License-Identifier: BSD-3-Clause

// An Autocomplete with its default field, which has the focus, and eight options below it: at
// rest, and with a mouse pointer on the second option. The part container is
// the surface of the list, option_<i> its rows and label_<i> their texts.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    function option(index: int): AutocompleteOption {
        return auto.optionAt(index) as AutocompleteOption;
    }

    parts: ({
            field: surface(auto.fieldItem),
            container: surface(auto.optionsItem),
            option_0: surface(scene.option(0)),
            label_0: text(scene.option(0)?.labelItem),
            option_1: surface(scene.option(1)),
            label_1: text(scene.option(1)?.labelItem),
            option_2: surface(scene.option(2)),
            label_2: text(scene.option(2)?.labelItem)
        })
    pointerTarget: scene.sceneState === "option_hovered" ? scene.option(1) : null
    target: auto

    Component.onCompleted: auto.forceActiveFocus()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Autocomplete {
        id: auto

        x: 16
        y: 16
        optionsBuilder: text => ["One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight"]
        width: scene.width - 32
    }
}
