// SPDX-License-Identifier: BSD-3-Clause

// A vertical divider of 48 high, centered. The part line is the painted line
// inside the divider's wider box.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            line: surface(divider.lineItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    VerticalDivider {
        id: divider

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        height: 48
    }
}
