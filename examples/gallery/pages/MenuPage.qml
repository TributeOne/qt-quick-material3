// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Menu: PopupMenuButton at the start and at the end of a row (the menu grows from the
// nearer edge), over and under its button, a menu with a separator and a disabled entry,
// a menu that scrolls, and a menu opened by a text button.
Item {
    id: root

    property string chosen: qsTr("nothing yet")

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
            spacing: 8

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("chosen: %1").arg(root.chosen)
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("PopupMenuButton, over the button, at the start and at the end")
            }

            RowLayout {
                Layout.fillWidth: true

                PopupMenuButton {
                    objectName: "startMenuButton"
                    Accessible.name: qsTr("More")

                    MenuItem {
                        text: qsTr("Rename")
                        onTriggered: root.chosen = text
                    }

                    MenuItem {
                        text: qsTr("Duplicate")
                        onTriggered: root.chosen = text
                    }

                    MenuSeparator {}

                    MenuItem {
                        text: qsTr("Delete")
                        enabled: false
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                PopupMenuButton {
                    objectName: "endMenuButton"
                    Accessible.name: qsTr("More")

                    MenuItem {
                        text: qsTr("Share")
                        onTriggered: root.chosen = text
                    }

                    MenuItem {
                        text: qsTr("An entry with a longer text")
                        onTriggered: root.chosen = text
                    }
                }
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("PopupMenuButton, under the button")
            }

            PopupMenuButton {
                objectName: "underMenuButton"
                Accessible.name: qsTr("More")
                position: PopupMenuButton.Under
                onMenuCanceled: root.chosen = qsTr("canceled")

                MenuItem {
                    text: qsTr("First")
                    onTriggered: root.chosen = text
                }

                MenuItem {
                    text: qsTr("Second")
                    onTriggered: root.chosen = text
                }
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("a menu that scrolls, opened by a text button")
            }

            TextButton {
                id: scrollingOpener

                objectName: "scrollingMenuOpener"
                text: qsTr("Open")
                onClicked: scrolling.popup(scrollingOpener, 0, scrollingOpener.height)

                Menu {
                    id: scrolling

                    objectName: "scrollingMenu"

                    Repeater {
                        model: 30

                        MenuItem {
                            required property int index

                            text: qsTr("Entry %1").arg(index + 1)
                            onTriggered: root.chosen = text
                        }
                    }
                }
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("a separator in a layout")
            }

            MenuSeparator {
                Layout.fillWidth: true
            }
        }
    }
}
