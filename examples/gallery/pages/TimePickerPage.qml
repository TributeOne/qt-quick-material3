// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// TimePicker with the time it gives, with 12 and with 24 hours, on the ground of a dialog, and in
// the wide form, which scrolls sideways where the page is narrower.
Item {
    id: root

    // The time of the first picker, as it tells it
    property string chosen: "7:15"

    component Ground: Rectangle {
        radius: 28
        color: root.Theme.colorScheme.surfaceContainerHigh
    }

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
            spacing: 0

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("12 hours")
            }

            Ground {
                Layout.fillWidth: true
                Layout.maximumWidth: 358
                Layout.preferredHeight: 468

                TimePicker {
                    id: morning

                    objectName: "twelveHours"
                    anchors.fill: parent
                    anchors.margins: 24
                    landscape: false
                    locale: Qt.locale("en_US")
                    initialTime: ({
                            hour: 7,
                            minute: 15
                        })
                    onTimeChanged: time => root.chosen = time.hour + ":" + String(time.minute).padStart(2, "0")
                }
            }

            PageText {
                objectName: "chosenTime"
                Layout.topMargin: 8
                text: root.chosen
            }

            SectionTitle {
                text: qsTr("24 hours")
            }

            Ground {
                Layout.fillWidth: true
                Layout.maximumWidth: 358
                Layout.preferredHeight: 468

                TimePicker {
                    objectName: "day"
                    anchors.fill: parent
                    anchors.margins: 24
                    landscape: false
                    alwaysUse24HourFormat: true
                    locale: Qt.locale("en_US")
                    initialTime: ({
                            hour: 19,
                            minute: 40
                        })
                }
            }

            SectionTitle {
                text: qsTr("Landscape")
            }

            Flickable {
                Layout.fillWidth: true
                Layout.preferredHeight: 342
                contentWidth: wide.width
                clip: true

                Ground {
                    id: wide

                    width: 572
                    height: 342

                    TimePicker {
                        objectName: "wide"
                        anchors.fill: parent
                        anchors.margins: 24
                        landscape: true
                        locale: Qt.locale("en_US")
                        initialTime: ({
                                hour: 7,
                                minute: 15
                            })
                    }
                }
            }
        }
    }
}
