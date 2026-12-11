// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// ListTile and SwitchListTile: tiles of one, two and three lines, with icons before and
// after the texts, selected and disabled, and one with a switch. A tap on the selectable
// tile selects it; a tap on the last one toggles its switch.
Item {
    id: root

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            spacing: 0

            ListTile {
                objectName: "oneLineTile"
                Layout.fillWidth: true
                title: qsTr("One line")
            }

            ListTile {
                objectName: "twoLineTile"
                Layout.fillWidth: true
                title: qsTr("Two lines")
                subtitle: qsTr("Supporting text")
            }

            ListTile {
                objectName: "threeLineTile"
                Layout.fillWidth: true
                isThreeLine: true
                title: qsTr("Three lines")
                subtitle: qsTr("Supporting text\nSecond line")
            }

            ListTile {
                objectName: "iconsTile"
                Layout.fillWidth: true
                title: qsTr("Leading and trailing")
                subtitle: qsTr("An icon on each side")

                leading: Icon {
                    name: "bookmark_border"
                }
                trailing: Icon {
                    name: "more_vert"
                }
            }

            ListTile {
                id: selectableTile

                objectName: "selectableTile"
                Layout.fillWidth: true
                selected: true
                title: selectableTile.selected ? qsTr("Selected") : qsTr("Not selected")
                subtitle: qsTr("Tap to change")
                onClicked: selectableTile.selected = !selectableTile.selected

                leading: Icon {
                    name: "bookmark_border"
                }
            }

            ListTile {
                objectName: "denseTile"
                Layout.fillWidth: true
                dense: true
                title: qsTr("Dense")
                subtitle: qsTr("Supporting text")
            }

            ListTile {
                objectName: "disabledTile"
                Layout.fillWidth: true
                enabled: false
                title: qsTr("Disabled")
                subtitle: qsTr("Supporting text")

                leading: Icon {
                    name: "bookmark_border"
                }
            }

            SwitchListTile {
                id: switchTile

                objectName: "switchTile"
                Layout.fillWidth: true
                title: qsTr("With a switch")
                subtitle: switchTile.checked ? qsTr("On") : qsTr("Off")

                secondary: Icon {
                    name: "bookmark_border"
                }
            }
        }
    }
}
