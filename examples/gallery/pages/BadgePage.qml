// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Badge: the small and the large one on an icon, a count that the buttons change, on icon
// buttons, which take the taps on the badge, at other places, and with colors and sizes of its
// own. The switch takes the badges of the first section away.
Item {
    id: root

    property int count: 98
    property int taps: 0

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
            spacing: 16

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("On an icon")
            }

            Row {
                spacing: 32

                Badge {
                    objectName: "smallBadge"
                    anchors.verticalCenter: parent.verticalCenter
                    isLabelVisible: visibleSwitch.checked

                    Icon {
                        name: "mail"
                    }
                }

                Badge {
                    anchors.verticalCenter: parent.verticalCenter
                    isLabelVisible: visibleSwitch.checked
                    label: qsTr("3")

                    Icon {
                        name: "notifications"
                    }
                }

                Badge {
                    anchors.verticalCenter: parent.verticalCenter
                    isLabelVisible: visibleSwitch.checked
                    label: qsTr("new")

                    Icon {
                        name: "album"
                    }
                }

                Switch {
                    id: visibleSwitch

                    anchors.verticalCenter: parent.verticalCenter
                    checked: true
                    text: qsTr("Badges are visible")
                }
            }

            SectionTitle {
                text: qsTr("A count, at most 99")
            }

            Row {
                spacing: 32

                Badge {
                    objectName: "countBadge"
                    anchors.verticalCenter: parent.verticalCenter
                    count: root.count
                    maxCount: 99

                    Icon {
                        name: "mail"
                    }
                }

                OutlinedButton {
                    objectName: "less"
                    text: qsTr("Less")
                    enabled: root.count > 0
                    onClicked: --root.count
                }

                OutlinedButton {
                    objectName: "more"
                    text: qsTr("More")
                    onClicked: ++root.count
                }
            }

            SectionTitle {
                text: qsTr("In an icon button")
            }

            Row {
                spacing: 16

                IconButton {
                    id: plainButton

                    objectName: "plainButton"
                    icon.name: "mail"
                    tooltip: qsTr("Mail")
                    onClicked: ++root.taps

                    Badge {
                        parent: plainButton.iconItem
                        anchors.fill: parent
                        z: 1

                        Item {}
                    }
                }

                IconButton {
                    id: tonalButton

                    objectName: "tonalButton"
                    icon.name: "notifications"
                    variant: IconButton.FilledTonal
                    tooltip: qsTr("Notifications")
                    onClicked: ++root.taps

                    Badge {
                        parent: tonalButton.iconItem
                        anchors.fill: parent
                        z: 1
                        label: qsTr("12")

                        Item {}
                    }
                }
            }

            PageText {
                objectName: "taps"
                text: qsTr("Taps: %1").arg(root.taps)
            }

            SectionTitle {
                text: qsTr("At other places")
            }

            Row {
                spacing: 32

                Badge {
                    alignment: Qt.AlignTop | Qt.AlignLeft

                    Icon {
                        name: "mail"
                    }
                }

                Badge {
                    alignment: Qt.AlignBottom | Qt.AlignRight
                    label: qsTr("3")

                    Icon {
                        name: "mail"
                    }
                }

                Badge {
                    offset: Qt.point(10, -8)
                    label: qsTr("3")

                    Icon {
                        name: "mail"
                    }
                }
            }

            SectionTitle {
                text: qsTr("Own colors and sizes, and without an icon")
            }

            Row {
                id: ownRow

                spacing: 32

                Badge {
                    backgroundColor: ownRow.Theme.colorScheme.primary
                    smallSize: 12

                    Icon {
                        name: "mail"
                    }
                }

                Badge {
                    backgroundColor: ownRow.Theme.colorScheme.tertiaryContainer
                    textColor: ownRow.Theme.colorScheme.onTertiaryContainer
                    textStyle: ownRow.Theme.textTheme.titleSmall
                    largeSize: 24
                    horizontalPadding: 8
                    label: qsTr("12")

                    Icon {
                        name: "mail"
                    }
                }

                Badge {
                    anchors.verticalCenter: parent.verticalCenter
                    label: qsTr("new")
                }
            }
        }
    }
}
