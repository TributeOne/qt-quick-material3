// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// LinearProgressIndicator and CircularProgressIndicator: with a few values and
// indeterminate.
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
                text: qsTr("linear: 0, 0.25, 0.5, 1")
            }

            Repeater {
                model: root.values

                LinearProgressIndicator {
                    required property real modelData

                    objectName: "linear" + modelData * 100
                    Layout.fillWidth: true
                    value: modelData
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("linear, indeterminate")
            }

            LinearProgressIndicator {
                objectName: "linearIndeterminate"
                Layout.fillWidth: true
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("linear, minHeight 8, borderRadius 4")
            }

            LinearProgressIndicator {
                objectName: "linearRound"
                Layout.fillWidth: true
                minHeight: 8
                borderRadius: 4
                value: 0.5
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("circular: 0, 0.25, 0.5, 1")
            }

            RowLayout {
                spacing: 24

                Repeater {
                    model: root.values

                    CircularProgressIndicator {
                        required property real modelData

                        objectName: "circular" + modelData * 100
                        value: modelData
                    }
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("circular, indeterminate")
            }

            CircularProgressIndicator {
                objectName: "circularIndeterminate"
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("circular, with a track and round ends")
            }

            CircularProgressIndicator {
                objectName: "circularTrack"
                backgroundColor: Theme.colorScheme.secondaryContainer
                strokeCap: CircularProgressIndicator.Round
                value: 0.6
            }
        }
    }
}
