// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// The shape tokens: one rectangle per corner radius of Shapes, with its name and value.
Item {
    id: root

    readonly property list<string> scaleNames: ["none", "extraSmall", "small", "medium", "large", "extraLarge", "full"]
    // the values that round two corners only
    readonly property list<string> partNames: ["extraSmallTop", "extraLargeTop", "largeStart", "largeEnd"]
    readonly property color shapeColor: Theme.dark ? "#505050" : "#c8c8c8"

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        GridLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            columns: 2
            columnSpacing: 24
            rowSpacing: 12

            Repeater {
                model: root.scaleNames

                Rectangle {
                    required property string modelData
                    // the place in the Repeater's list, and so the row
                    required property int index

                    objectName: modelData + "Shape"
                    Layout.row: index
                    Layout.column: 0
                    implicitWidth: 120
                    implicitHeight: 64
                    radius: Shapes[modelData]
                    color: root.shapeColor
                }
            }

            Repeater {
                model: root.scaleNames

                PageText {
                    required property string modelData
                    required property int index

                    Layout.row: index
                    Layout.column: 1
                    Layout.fillWidth: true
                    // full has no number of its own in the source
                    text: modelData === "full" ? qsTr("full\nhalf of the shorter side") : modelData + "\n" + Shapes[modelData]
                    wrapMode: Text.Wrap
                }
            }

            Repeater {
                model: root.partNames

                Rectangle {
                    id: part

                    required property string modelData
                    required property int index
                    readonly property real corner: Shapes[modelData]
                    readonly property bool roundsTop: modelData.endsWith("Top")
                    // start is the left side: the gallery is laid out from left to right
                    readonly property bool roundsStart: modelData.endsWith("Start")
                    readonly property bool roundsEnd: modelData.endsWith("End")

                    objectName: modelData + "Shape"
                    Layout.row: root.scaleNames.length + index
                    Layout.column: 0
                    implicitWidth: 120
                    implicitHeight: 64
                    topLeftRadius: roundsTop || roundsStart ? corner : 0
                    topRightRadius: roundsTop || roundsEnd ? corner : 0
                    bottomLeftRadius: roundsStart ? corner : 0
                    bottomRightRadius: roundsEnd ? corner : 0
                    color: root.shapeColor
                }
            }

            Repeater {
                model: root.partNames

                PageText {
                    required property string modelData
                    required property int index

                    Layout.row: root.scaleNames.length + index
                    Layout.column: 1
                    Layout.fillWidth: true
                    text: modelData + "\n" + Shapes[modelData]
                }
            }
        }
    }
}
