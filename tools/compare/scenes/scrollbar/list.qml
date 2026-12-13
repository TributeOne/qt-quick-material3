// SPDX-License-Identifier: BSD-3-Clause

// A list with nothing on it but its scroll bar, which stays: at 100 of 600, and past its ends.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            thumb: surface(bar.thumbItem)
        })
    // a Flickable goes back to its end while it is made
    Component.onCompleted: list.contentY = scene.sceneState === "past_start" ? -20 : scene.sceneState === "past_end" ? 430 : 100

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flickable {
        id: list

        anchors.fill: parent
        contentHeight: 600

        ScrollBar.vertical: ScrollBar {
            id: bar

            policy: ScrollBar.AlwaysOn
        }
    }
}
