// SPDX-License-Identifier: BSD-3-Clause

// A divider of 200 wide, centered. The part line is the painted line inside
// the divider's higher box.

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

    Divider {
        id: divider

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 200
    }
}
