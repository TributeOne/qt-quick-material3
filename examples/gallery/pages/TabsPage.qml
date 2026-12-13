// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// TabBar: a primary and a secondary bar, icons with and without a text, a bar that scrolls,
// and one whose last tab joins and leaves. Below each a line names the chosen tab.
Item {
    id: root

    // The line below a bar: the index of its chosen tab, counted from 1
    component ChosenText: PageText {
        required property TabBar bar

        Layout.leftMargin: 16
        text: qsTr("Chosen: %1 of %2").arg(bar.currentIndex + 1).arg(bar.count)
    }

    component Heading: SectionTitle {
        Layout.leftMargin: 16
        Layout.rightMargin: 16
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
            anchors.topMargin: 16
            spacing: 8

            Heading {
                text: qsTr("Primary")
            }

            TabBar {
                id: primary

                objectName: "primary"
                Layout.fillWidth: true

                TabButton {
                    text: qsTr("Artists")
                }

                TabButton {
                    text: qsTr("Albums")
                }

                TabButton {
                    text: qsTr("Tracks")
                }

                TabButton {
                    text: qsTr("Playlists")
                }
            }

            ChosenText {
                bar: primary
            }

            Heading {
                text: qsTr("Secondary")
            }

            TabBar {
                id: secondary

                objectName: "secondary"
                Layout.fillWidth: true
                variant: TabBar.Secondary

                TabButton {
                    text: qsTr("All")
                }

                TabButton {
                    text: qsTr("Bookmarked")
                }

                TabButton {
                    text: qsTr("On this device")
                }
            }

            ChosenText {
                bar: secondary
            }

            Heading {
                text: qsTr("Icons")
            }

            TabBar {
                id: icons

                objectName: "icons"
                Layout.fillWidth: true

                TabButton {
                    Accessible.name: qsTr("Albums")
                    icon.name: "album"
                }

                TabButton {
                    Accessible.name: qsTr("Artists")
                    icon.name: "person"
                }

                TabButton {
                    Accessible.name: qsTr("Playlists")
                    icon.name: "queue_music"
                }
            }

            ChosenText {
                bar: icons
            }

            Heading {
                text: qsTr("Icons and texts")
            }

            TabBar {
                id: iconsAndTexts

                objectName: "iconsAndTexts"
                Layout.fillWidth: true

                TabButton {
                    text: qsTr("Albums")
                    icon.name: "album"
                }

                TabButton {
                    text: qsTr("Artists")
                    icon.name: "person"
                }

                TabButton {
                    text: qsTr("No icon")
                }
            }

            ChosenText {
                bar: iconsAndTexts
            }

            Heading {
                text: qsTr("Scrollable")
            }

            TabBar {
                id: scrollable

                objectName: "scrollable"
                Layout.fillWidth: true
                scrollable: true

                Repeater {
                    model: [qsTr("Jazz"), qsTr("Ambient"), qsTr("Folk"), qsTr("Electronic"), qsTr("Pop"), qsTr("Classical"), qsTr("Film music"), qsTr("Soul"), qsTr("Blues"), qsTr("Singer-songwriter")]

                    delegate: TabButton {
                        required property string modelData

                        text: modelData
                    }
                }
            }

            ChosenText {
                bar: scrollable
            }

            Heading {
                text: qsTr("Joins and leaves")
            }

            TabBar {
                id: changing

                objectName: "changing"
                Layout.fillWidth: true

                Repeater {
                    model: ListModel {
                        id: changingTabs

                        ListElement {
                            tab: 1
                        }

                        ListElement {
                            tab: 2
                        }

                        ListElement {
                            tab: 3
                        }
                    }

                    delegate: TabButton {
                        required property int tab

                        text: qsTr("Tab %1").arg(tab)
                    }
                }
            }

            ChosenText {
                bar: changing
            }

            Row {
                Layout.leftMargin: 16
                spacing: 8

                OutlinedButton {
                    text: qsTr("Add")
                    enabled: changingTabs.count < 6
                    onClicked: changingTabs.append({
                        tab: changingTabs.count + 1
                    })
                }

                OutlinedButton {
                    text: qsTr("Remove")
                    enabled: changingTabs.count > 1
                    onClicked: changingTabs.remove(changingTabs.count - 1)
                }
            }
        }
    }
}
