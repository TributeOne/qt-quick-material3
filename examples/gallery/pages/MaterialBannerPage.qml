// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// MaterialBanner: with one action beside the text, with an icon and two actions below it, and
// with an elevation. The banners reach from edge to edge of the page, as under an app bar. The
// second one goes when it is answered, and comes back with a button.
Item {
    id: root

    property string answer: qsTr("none")

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 0

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 0
                text: qsTr("One action")
            }

            MaterialBanner {
                objectName: "oneAction"
                Layout.fillWidth: true
                text: qsTr("The library was updated.")

                TextButton {
                    text: qsTr("Show")
                    onClicked: root.answer = qsTr("Show")
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("An icon and two actions")
            }

            MaterialBanner {
                id: offline

                objectName: "twoActions"
                Layout.fillWidth: true
                text: qsTr("The server cannot be reached. Tracks that are not on this device cannot be played.")

                leading: Icon {
                    name: "cloud_off"
                }

                TextButton {
                    text: qsTr("Dismiss")
                    onClicked: {
                        root.answer = qsTr("Dismiss");
                        offline.visible = false;
                    }
                }

                TextButton {
                    text: qsTr("Try again")
                    onClicked: root.answer = qsTr("Try again")
                }
            }

            TextButton {
                Layout.leftMargin: 4
                visible: !offline.visible
                text: qsTr("Show the banner again")
                onClicked: offline.visible = true
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("With an elevation")
            }

            MaterialBanner {
                objectName: "raised"
                Layout.fillWidth: true
                elevation: 1
                text: qsTr("The library was updated.")

                TextButton {
                    text: qsTr("Show")
                    onClicked: root.answer = qsTr("Show")
                }
            }

            PageText {
                objectName: "answer"
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Last answer: %1").arg(root.answer)
            }
        }
    }
}
