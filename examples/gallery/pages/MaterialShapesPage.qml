// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// MaterialShape with the shapes of MaterialShapes, the shapes of Material 3 Expressive: all
// 35 of them, one on its way to another by a slider, and one in an item that is wider than
// high, as a square and squashed.
Item {
    id: root

    // the values of MaterialShapes.Shape, in their order
    readonly property int shapeCount: MaterialShapes.Heart + 1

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
                text: qsTr("the shapes")
            }

            Wrap {
                Layout.fillWidth: true
                spacing: 12
                runSpacing: 12

                Repeater {
                    model: root.shapeCount

                    MaterialShape {
                        required property int index

                        objectName: "shape" + index
                        width: 48
                        height: 48
                        shape: index
                        color: Theme.colorScheme.primary
                    }
                }
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("from the cookie of nine sides to the heart, by the slider")
            }

            Slider {
                id: slider

                objectName: "morphSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Progress")
                value: 0.5
            }

            MaterialShape {
                objectName: "morph"
                Layout.preferredWidth: 96
                Layout.preferredHeight: 96
                shape: MaterialShapes.Cookie9Sided
                endShape: MaterialShapes.Heart
                progress: slider.value
                color: Theme.colorScheme.tertiary
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("160 by 64: squash 0, 0.5, 1")
            }

            Repeater {
                model: [0, 0.5, 1]

                MaterialShape {
                    required property real modelData

                    objectName: "squash" + modelData * 100
                    Layout.preferredWidth: 160
                    Layout.preferredHeight: 64
                    shape: MaterialShapes.Clover4Leaf
                    squash: modelData
                    color: Theme.colorScheme.secondaryContainer
                }
            }
        }
    }
}
