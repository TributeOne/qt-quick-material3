// SPDX-License-Identifier: BSD-3-Clause

// An alert dialog with the title "Title" and the content "Supporting text"
// alone, without an icon and without buttons, opened when the scene is
// created and captured settled. The part container is the dialog's
// background, title the line of the title, content the line of the content
// text. The barrier behind the dialog is in the picture only.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(dialog.background),
            title: text(dialog.titleItem),
            content: text(dialog.contentTextItem)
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
    }
}
