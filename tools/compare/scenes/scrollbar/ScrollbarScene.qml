// SPDX-License-Identifier: BSD-3-Clause

// A list with nothing on it but its scroll bar, which stays, at 100 of 600; the pointer goes to
// a spot on the thumb.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property alias bar: scrollBar
    property alias trackVisibility: scrollBar.trackVisibility

    pointerTarget: scene.sceneState === "mouse" ? spot : null
    parts: ({
            thumb: surface(scrollBar.thumbItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flickable {
        anchors.fill: parent
        contentHeight: 600
        contentY: 100

        ScrollBar.vertical: ScrollBar {
            id: scrollBar

            policy: ScrollBar.AlwaysOn
        }
    }

    Item {
        id: spot

        x: scene.width - 6
        y: 50
        width: 2
        height: 2
    }
}
