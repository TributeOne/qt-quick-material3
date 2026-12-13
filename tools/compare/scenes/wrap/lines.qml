// SPDX-License-Identifier: BSD-3-Clause

// Four text buttons in two lines, with a spacing of 8 and a runSpacing of 4. The parts are the
// four labels.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            label_0: text(first.labelItem),
            label_1: text(second.labelItem),
            label_2: text(third.labelItem),
            label_3: text(fourth.labelItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Wrap {
        runSpacing: 4
        spacing: 8
        width: parent.width

        TextButton {
            id: first

            text: "Accept"
        }
        TextButton {
            id: second

            text: "Search again"
        }
        TextButton {
            id: third

            text: "Enter by hand"
        }
        TextButton {
            id: fourth

            text: "Skip"
        }
    }
}
