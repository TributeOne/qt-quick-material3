// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// ExpansionTile: one that is closed, one that is open from the start, and a disabled one; a
// tile whose expanded belongs to the app, which closes the other when one is opened; and a tile
// in a card with other rows around it, which grows with the tile.
Item {
    id: root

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
                text: qsTr("Tiles")
            }

            ExpansionTile {
                objectName: "closedTile"
                Layout.fillWidth: true
                title: qsTr("Tracks")
                subtitle: qsTr("Three of them")

                content: Column {
                    ListTile {
                        width: parent.width
                        title: qsTr("First track")
                    }

                    ListTile {
                        width: parent.width
                        title: qsTr("Second track")
                    }

                    ListTile {
                        width: parent.width
                        title: qsTr("Third track")
                    }
                }
                leading: Icon {
                    name: "album"
                }
            }

            ExpansionTile {
                objectName: "openTile"
                Layout.fillWidth: true
                expanded: true
                title: qsTr("Open from the start")

                content: Item {
                    implicitHeight: details.height + 16

                    PageText {
                        id: details

                        x: 16
                        width: parent.width - 32
                        text: qsTr("A text in the content")
                        wrapMode: Text.Wrap
                    }
                }
            }

            ExpansionTile {
                objectName: "disabledTile"
                Layout.fillWidth: true
                enabled: false
                title: qsTr("Disabled")

                leading: Icon {
                    name: "album"
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("One open at a time")
            }

            Repeater {
                id: groups

                property int open: -1

                model: [qsTr("Small"), qsTr("Medium"), qsTr("Large")]

                ExpansionTile {
                    id: group

                    required property string modelData
                    required property int index

                    objectName: "groupTile"
                    Layout.fillWidth: true
                    title: group.modelData
                    expandable: false
                    expanded: groups.open === group.index
                    onClicked: groups.open = group.expanded ? -1 : group.index

                    content: ListTile {
                        title: qsTr("Inside")
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("In a card")
            }

            Card {
                objectName: "card"
                Layout.fillWidth: true
                leftInset: 8
                rightInset: 8

                Column {
                    id: versions

                    property int chosen: 0

                    width: parent.width

                    ListTile {
                        width: parent.width
                        title: qsTr("Two versions")
                        subtitle: qsTr("Choose the one to keep")
                    }

                    Repeater {
                        model: [qsTr("Original"), qsTr("Remastered")]

                        RadioListTile {
                            id: version

                            required property string modelData
                            required property int index

                            width: versions.width
                            title: version.modelData
                            checkable: false
                            autoExclusive: false
                            checked: versions.chosen === version.index
                            onClicked: versions.chosen = version.index
                        }
                    }

                    ExpansionTile {
                        objectName: "cardTile"
                        width: parent.width
                        title: qsTr("Tracks")

                        content: Column {
                            Repeater {
                                model: 8

                                ListTile {
                                    id: track

                                    required property int index

                                    width: parent.width
                                    dense: true
                                    title: qsTr("Track %1").arg(track.index + 1)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
