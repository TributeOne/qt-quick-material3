// SPDX-License-Identifier: BSD-3-Clause

// Twelve icons at the default size, six in a row, one part per icon, named as
// the icon.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property list<string> names: ["play_arrow", "pause", "skip_next", "skip_previous", "more_vert", "menu", "close", "check", "add", "delete", "home", "bookmark_border"]

    parts: {
        const icons = {};
        for (let i = 0; i < repeater.count; ++i)
            icons[scene.names[i]] = scene.icon(repeater.itemAt(i));
        return icons;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flow {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        spacing: 16
        width: 6 * 24 + 5 * spacing

        Repeater {
            id: repeater

            model: scene.names

            Icon {
                required property string modelData

                name: modelData
            }
        }
    }
}
