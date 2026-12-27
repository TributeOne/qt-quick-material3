// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// FlexibleBottomAppBar, the docked toolbar of Material 3 Expressive, from Compose Material 3
// (docs/decisions/0032, which takes from there what the original does not have, as
// docs/decisions/0025 takes a component from Material's Android library): a bar at the
// bottom of the page whose items share its width. The arrangement and the number of items
// are chosen above. The line at the top counts the clicks on its items. The original has no
// counterpart in the counter gallery.
Item {
    id: root

    property int clicks: 0

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        PageText {
            objectName: "state"
            text: qsTr("Clicks on items: %1").arg(root.clicks)
        }

        SectionTitle {
            text: qsTr("Arrangement")
        }

        RowLayout {
            spacing: 8

            RadioButton {
                objectName: "spaceBetween"
                text: qsTr("Space between")
                checked: true
            }

            RadioButton {
                id: fixed

                objectName: "fixed"
                text: qsTr("Fixed, 32 apart")
            }
        }

        SectionTitle {
            text: qsTr("Items")
        }

        RowLayout {
            spacing: 8

            RadioButton {
                id: three

                objectName: "three"
                text: qsTr("3")
            }

            RadioButton {
                objectName: "five"
                text: qsTr("5")
                checked: true
            }
        }
    }

    FlexibleBottomAppBar {
        id: bar

        objectName: "bar"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        horizontalArrangement: fixed.checked ? FlexibleBottomAppBar.FlexibleFixed : FlexibleBottomAppBar.Flexible

        Repeater {
            model: [
                {
                    icon: "arrow_back",
                    name: qsTr("Back")
                },
                {
                    icon: "edit",
                    name: qsTr("Edit")
                },
                {
                    icon: "favorite",
                    name: qsTr("Favorite")
                },
                {
                    icon: "share",
                    name: qsTr("Share")
                },
                {
                    icon: "more_vert",
                    name: qsTr("More")
                }
            ].slice(0, three.checked ? 3 : 5)

            IconButton {
                required property var modelData

                icon.name: modelData.icon
                text: modelData.name
                color: bar.contentColor
                onClicked: ++root.clicks
            }
        }
    }
}
