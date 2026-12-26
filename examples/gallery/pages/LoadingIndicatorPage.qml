// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// LoadingIndicator, the loading indicator of Material 3 Expressive: indeterminate and with a
// few values, on its own and contained, larger, with other shapes, and with the value of a
// slider.
Item {
    id: root

    readonly property list<real> values: [0, 0.25, 0.5, 1]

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
            spacing: 12

            PageText {
                text: qsTr("indeterminate")
            }

            LoadingIndicator {
                objectName: "indeterminate"
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("contained, indeterminate")
            }

            LoadingIndicator {
                objectName: "containedIndeterminate"
                contained: true
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("with a value: 0, 0.25, 0.5, 1")
            }

            RowLayout {
                spacing: 24

                Repeater {
                    model: root.values

                    LoadingIndicator {
                        required property real modelData

                        objectName: "determinate" + modelData * 100
                        value: modelData
                    }
                }
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("contained, with a value: 0, 0.25, 0.5, 1")
            }

            RowLayout {
                spacing: 24

                Repeater {
                    model: root.values

                    LoadingIndicator {
                        required property real modelData

                        objectName: "containedDeterminate" + modelData * 100
                        contained: true
                        value: modelData
                    }
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("96 by 96, indeterminate")
            }

            LoadingIndicator {
                objectName: "large"
                Layout.preferredWidth: 96
                Layout.preferredHeight: 96
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("other shapes: triangle, square, heart")
            }

            LoadingIndicator {
                objectName: "otherShapes"
                polygons: [MaterialShapes.Triangle, MaterialShapes.Square, MaterialShapes.Heart]
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("the value of the slider")
            }

            Slider {
                id: slider

                objectName: "valueSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Value")
                value: 0.4
            }

            LoadingIndicator {
                objectName: "sliderValue"
                contained: true
                value: slider.value
            }
        }
    }
}
