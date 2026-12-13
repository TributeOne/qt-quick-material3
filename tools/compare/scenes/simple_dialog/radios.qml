// SPDX-License-Identifier: BSD-3-Clause

// A simple dialog with two list tiles with a radio button, captured settled.
// The barrier behind the dialog is in the picture only.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(dialog.background),
            title: text(dialog.titleItem),
            row_0: surface(first),
            text_0: text(first.titleItem),
            row_1: surface(second),
            text_1: text(second.titleItem)
        })

    Component.onCompleted: dialog.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    SimpleDialog {
        id: dialog

        title: "Sort by"

        RadioListTile {
            id: first

            checked: true
            title: "Name"
        }
        RadioListTile {
            id: second

            title: "Date"
        }
    }
}
