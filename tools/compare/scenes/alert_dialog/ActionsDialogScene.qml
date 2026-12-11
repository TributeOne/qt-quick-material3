// SPDX-License-Identifier: BSD-3-Clause

// The scenes alert_dialog/actions and alert_dialog/icon: an alert dialog with
// the title "Title", the content "Supporting text" and the two text buttons
// "Cancel" and "OK", opened when the scene is created and captured settled.
// The scene icon sets dialogIcon, the name of the icon above the title.
//
// The part container is the dialog's background, icon the square of the
// icon, title the line of the title, content the line of the content text.
// action_0 and action_1 are the painted boxes of the two buttons, their
// backgrounds, which are smaller than the buttons where the theme pads
// buttons to the minimum interactive size. The buttons are the children of
// the button box in the dialog's footer and are named here by their ids:
// they are the box's itemAt(0) and itemAt(1). The barrier behind the dialog
// is in the picture only.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    // Not "icon": that is the function of the scene that makes an icon part.
    property alias dialogIcon: dialog.icon

    parts: {
        const listed = {
            container: surface(dialog.background),
            title: text(dialog.titleItem),
            content: text(dialog.contentTextItem),
            action_0: surface(cancelButton.background),
            action_1: surface(okButton.background)
        };
        if (dialog.icon.length > 0)
            listed.icon = icon(dialog.iconItem);
        return listed;
    }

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

            TextButton {
                id: okButton

                text: "OK"
            }
        }
    }
}
