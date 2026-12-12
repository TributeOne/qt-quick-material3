// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// The tokens that are plain numbers: the levels of Elevations and the opacities of
// StateLayers, as a table.
Item {
    id: root

    readonly property list<string> elevationNames: ["level0", "level1", "level2", "level3", "level4", "level5"]
    readonly property list<string> opacityNames: ["hoverOpacity", "focusOpacity", "pressedOpacity", "disabledContentOpacity", "disabledContainerOpacity"]

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            spacing: 8

            PageText {
                text: "Elevations"
                font.bold: true
            }

            Repeater {
                model: root.elevationNames

                RowLayout {
                    id: elevationRow

                    required property string modelData

                    Layout.fillWidth: true

                    PageText {
                        Layout.fillWidth: true
                        text: elevationRow.modelData
                    }

                    PageText {
                        objectName: elevationRow.modelData + "Value"
                        text: Elevations[elevationRow.modelData]
                    }
                }
            }

            PageText {
                Layout.topMargin: 16
                text: "StateLayers"
                font.bold: true
            }

            Repeater {
                model: root.opacityNames

                RowLayout {
                    id: opacityRow

                    required property string modelData

                    Layout.fillWidth: true

                    PageText {
                        Layout.fillWidth: true
                        text: opacityRow.modelData
                    }

                    PageText {
                        objectName: opacityRow.modelData + "Value"
                        text: StateLayers[opacityRow.modelData]
                    }
                }
            }
        }
    }
}
