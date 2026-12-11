// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// ElevationShadow: one surface per level of Elevations, with its shadow, on the window.
Item {
    id: root

    readonly property list<string> levelNames: ["level0", "level1", "level2", "level3", "level4", "level5"]

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 64
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 32
            spacing: 40

            Repeater {
                model: root.levelNames

                Item {
                    id: level

                    required property string modelData
                    readonly property real elevation: Elevations[modelData]

                    objectName: modelData + "Surface"
                    implicitWidth: 200
                    implicitHeight: 64

                    ElevationShadow {
                        anchors.fill: surface
                        radius: surface.radius
                        elevation: level.elevation
                        color: level.Theme.colorScheme.shadow
                    }

                    Rectangle {
                        id: surface

                        anchors.fill: parent
                        radius: Shapes.medium
                        color: level.Theme.colorScheme.surfaceContainerLow

                        Text {
                            anchors.centerIn: parent
                            text: level.modelData + ": " + level.elevation
                            color: level.Theme.colorScheme.onSurface
                            font.pixelSize: 16
                        }
                    }
                }
            }
        }
    }
}
