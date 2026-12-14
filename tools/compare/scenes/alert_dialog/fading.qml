// SPDX-License-Identifier: BSD-3-Clause

// An alert dialog on its way in, with a text button and a filled one: the states are time points
// counted from the scene's creation. The dialog fades as one picture. The parts are those of
// ActionsDialogScene.qml.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(dialog.background),
            title: text(dialog.titleItem),
            content: text(dialog.contentTextItem),
            action_0: surface(cancelButton.background),
            action_1: surface(okButton.background)
        })

    Component.onCompleted: dialog.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    AlertDialog {
        id: dialog

        content: "Supporting text"
        title: "Title"

        footer: DialogButtonBox {
            TextButton {
                id: cancelButton

                text: "Cancel"
            }

            FilledButton {
                id: okButton

                text: "OK"
            }
        }
    }
}
