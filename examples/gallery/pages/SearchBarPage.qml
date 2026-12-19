// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SearchBar: with a hint, whose search the line below it shows; with a search icon before the
// text and two buttons after it, the first of which clears the text; and disabled. The keyboard's
// enter key of the first two says Search. A tap anywhere on a bar but on its buttons gives it the
// focus.
Item {
    id: root

    property string searched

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

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("With a hint")
            }

            SearchBar {
                id: hintBar

                objectName: "hintBar"
                Layout.fillWidth: true
                // the source's constraints (generated/search_bar_defaults_m3.g.dart:68)
                Layout.maximumWidth: 800
                placeholderText: qsTr("Search")
                EnterKey.type: Qt.EnterKeySearch
                onAccepted: root.searched = hintBar.text
            }

            PageText {
                objectName: "searched"
                text: qsTr("Searched: %1").arg(root.searched)
            }

            SectionTitle {
                text: qsTr("With leading and trailing")
            }

            SearchBar {
                id: iconsBar

                objectName: "iconsBar"
                Layout.fillWidth: true
                Layout.maximumWidth: 800
                placeholderText: qsTr("Search")
                EnterKey.type: Qt.EnterKeySearch
                onAccepted: root.searched = iconsBar.text

                leading: Icon {
                    name: "search"
                }
                trailing: [
                    IconButton {
                        tooltip: qsTr("Clear")
                        icon.name: "close"
                        onClicked: iconsBar.clear()
                    },
                    IconButton {
                        tooltip: qsTr("More")
                        icon.name: "more_vert"
                    }
                ]
            }

            SectionTitle {
                text: qsTr("Disabled")
            }

            SearchBar {
                objectName: "disabledBar"
                Layout.fillWidth: true
                Layout.maximumWidth: 800
                enabled: false
                placeholderText: qsTr("Search")

                leading: Icon {
                    name: "search"
                }
            }
        }
    }
}
