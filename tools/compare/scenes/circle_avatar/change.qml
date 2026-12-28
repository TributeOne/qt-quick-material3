// SPDX-License-Identifier: BSD-3-Clause

// An avatar 100 ms into a change of its radius and its color.

import QtQuick
import Material3

AvatarScene {
    id: scene

    property bool changed: false

    avatars: [avatar]

    Component.onCompleted: {
        // the change comes when the avatar is complete: until then it is its first look
        Qt.callLater(() => scene.changed = true);
    }

    CircleAvatar {
        id: avatar

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        backgroundColor: scene.changed ? scene.Theme.colorScheme.tertiary : scene.Theme.colorScheme.primaryContainer
        radius: scene.changed ? 30 : 16
        text: "AH"
    }
}
