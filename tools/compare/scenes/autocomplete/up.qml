// SPDX-License-Identifier: BSD-3-Clause

// An Autocomplete at the lower edge with its two options above it. The part container is the
// surface of the list, option_<i> its rows and label_<i> their texts.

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
            label_1: text(scene.option(1)?.labelItem)
        })
    target: auto

    Component.onCompleted: auto.forceActiveFocus()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Autocomplete {
        id: auto

        x: 16
        y: scene.height - auto.height - 16
        optionsBuilder: text => ["One", "Two"]
        optionsViewOpenDirection: Autocomplete.Up
        width: scene.width - 32
    }
}
