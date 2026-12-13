// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// BottomAppBar: a row of icon buttons, one area to tap over the whole content with an icon
// above a line of text, and a bar at the window's lower edge, which keeps its content out of
// the window's insets. The bars in the sections are not at that edge: primary is false. The
// sections and their texts are the same in the counter gallery.
Item {
    id: root

    property int taps: 0

    Flickable {
        anchors.top: parent.top
        anchors.bottom: lowerBar.top
        width: parent.width
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 8

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Icon buttons")
            }

            BottomAppBar {
                objectName: "iconButtonsBar"
                Layout.fillWidth: true
                primary: false

                RowLayout {
                    anchors.fill: parent
                    spacing: 0

                    IconButton {
                        tooltip: qsTr("Menu")
                        icon.name: "menu"
                    }

                    IconButton {
                        tooltip: qsTr("Search")
                        icon.name: "search"
                    }

                    IconButton {
                        tooltip: qsTr("Bookmark")
                        icon.name: "bookmark_border"
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    IconButton {
                        tooltip: qsTr("More")
                        icon.name: "more_vert"
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("One area to tap")
            }

            BottomAppBar {
                objectName: "tapAreaBar"
                Layout.fillWidth: true
                primary: false

                TapArea {
                    anchors.fill: parent
                    iconName: "queue_music"
                    text: qsTr("Queue")
                    onClicked: ++root.taps
                }
            }

            PageText {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Taps: %1").arg(root.taps)
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("At the window's lower edge")
            }

            PageText {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("The bar below this page reaches under the home indicator.")
                wrapMode: Text.Wrap
            }
        }
    }

    BottomAppBar {
        id: lowerBar

        objectName: "lowerBar"
        // from edge to edge of the window; the page lies between the insets (GalleryRoute.qml)
        anchors.bottom: parent.bottom
        x: root.Window.contentItem ? -root.Window.contentItem.SafeArea.margins.left : 0
        width: parent.width + (root.Window.contentItem ? root.Window.contentItem.SafeArea.margins.left + root.Window.contentItem.SafeArea.margins.right : 0)

        RowLayout {
            anchors.fill: parent
            spacing: 0

            IconButton {
                tooltip: qsTr("Play")
                icon.name: "play_arrow"
            }

            Label {
                Layout.fillWidth: true
                text: qsTr("Title")
            }

            IconButton {
                tooltip: qsTr("Info")
                icon.name: "info_outline"
            }
        }
    }

    // An icon above a line of text in the middle of an area that is one button, as an
    // InkWell of the source is, with the state layer of a button
    component TapArea: AbstractButton {
        id: area

        property string iconName

        onCanceled: layer.cancel()

        HoverSensor {
            id: sensor
        }

        background: StateLayer {
            id: layer

            color: area.Theme.colorScheme.onSurface
            hovered: sensor.hovered
            focused: area.visualFocus
            pressed: area.down
            pressX: area.pressX
            pressY: area.pressY
        }

        contentItem: Item {
            Column {
                anchors.centerIn: parent

                Icon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    name: area.iconName
                }

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: area.text
                }
            }
        }
    }
}
