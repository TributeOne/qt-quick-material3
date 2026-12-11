// SPDX-License-Identifier: BSD-3-Clause

// One icon at four sizes in a row, centered on one line. The parts are
// size_18, size_24, size_36 and size_48.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property list<int> sizes: [18, 24, 36, 48]

    parts: {
        const icons = {};
        for (let i = 0; i < repeater.count; ++i)
            icons["size_" + scene.sizes[i]] = scene.icon(repeater.itemAt(i));
        return icons;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Row {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 16

        Repeater {
            id: repeater

            model: scene.sizes

            Icon {
                required property int modelData

                anchors.verticalCenter: parent.verticalCenter
                name: "home"
                size: modelData
            }
        }
    }
}
