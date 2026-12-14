// SPDX-License-Identifier: BSD-3-Clause

// The second message of a messenger, after the first, a floating one with an action and a close
// icon, was removed: the bar of text.qml, with nothing left of the first. The parts are those of
// SnackBarScene.qml.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(messenger.snackBar.background),
            label: text(messenger.snackBar.labelItem)
        })

    Component.onCompleted: {
        messenger.showSnackBar({
            "content": "First",
            "actionLabel": "Action",
            "behavior": SnackBar.Floating,
            "showCloseIcon": true
        });
        messenger.showSnackBar({
            "content": "Supporting text"
        });
        messenger.removeCurrentSnackBar();
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    SnackBarMessenger {
        id: messenger
    }
}
