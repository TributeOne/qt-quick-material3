// SPDX-License-Identifier: BSD-3-Clause

// The scenes tooltip/*: a tooltip with the message "Settings" around a
// target of 40 x 40, the size of an icon button, in the horizontal middle of
// a scene of 240 x 120, shown when the scene is created and captured
// settled. atBottom puts the target 16 from the bottom of the scene, where
// the tooltip has no room below it and shows above; otherwise it is 16 from
// the top and the tooltip shows below.
//
// The part target is the box the tooltip is around, container the tooltip's
// background and label the line of the message.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property bool atBottom: false

    parts: ({
            target: surface(box),
            container: surface(tooltip.background),
            label: text(tooltip.labelItem)
        })

    Component.onCompleted: tooltip.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Item {
        id: box

        x: (scene.width - box.width) / 2
        y: scene.atBottom ? scene.height - 16 - box.height : 16
        width: 40
        height: 40

        Tooltip {
            id: tooltip

            message: "Settings"
        }
    }
}
