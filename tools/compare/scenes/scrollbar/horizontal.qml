// SPDX-License-Identifier: BSD-3-Clause

// The bar of a list that scrolls sideways, at 100 of 600.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            thumb: surface(bar.thumbItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flickable {
        anchors.fill: parent
        contentWidth: 600
        contentX: 100

        ScrollBar.horizontal: ScrollBar {
            id: bar

            policy: ScrollBar.AlwaysOn
        }
    }
}
