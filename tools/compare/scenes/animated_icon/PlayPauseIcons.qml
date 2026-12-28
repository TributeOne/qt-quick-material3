// SPDX-License-Identifier: BSD-3-Clause

// The scenes animated_icon/*: AnimatedIcons.PlayPause at five moments of its
// progress, in a row. An icon part is the icon, a square of its size.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property list<int> percents: [0, 25, 50, 75, 100]
    // transparent: the color the icon has by itself
    property color iconColor: "transparent"

    parts: {
        const icons = {};
        for (let i = 0; i < repeater.count; ++i)
            icons["progress_" + scene.percents[i]] = scene.icon(repeater.itemAt(i));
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

            model: scene.percents

            AnimatedIcon {
                id: icon

                required property int modelData

                icon: AnimatedIcons.PlayPause
                progress: icon.modelData / 100
                size: 32
                Component.onCompleted: {
                    if (scene.iconColor.a > 0)
                        icon.color = scene.iconColor;
                }
            }
        }
    }
}
