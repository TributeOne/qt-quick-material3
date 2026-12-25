// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// The buttons: TextButton, FilledButton (also tonal), OutlinedButton and the four variants
// of IconButton. Each row of label buttons has the button with and without an icon,
// enabled and disabled; the text buttons end with one whose icon stands after the label
// (iconAlignment); below the outlined ones, one in the error color of the scheme
// (foregroundColor and sideColor). The last row of icon buttons are toggle buttons: a
// click checks them. The line at the top counts the clicks. The rows wrap when the window
// is narrower than a row, as on a phone.
Item {
    id: root

    property int clicks: 0

    // The four variants of the icon button
    component IconRow: Flow {
        id: iconRow

        property bool checkable: false
        property bool buttonsEnabled: true

        Layout.fillWidth: true
        spacing: 16

        Repeater {
            model: [
                {
                    "name": "Standard",
                    "variant": IconButton.Standard
                },
                {
                    "name": "Filled",
                    "variant": IconButton.Filled
                },
                {
                    "name": "FilledTonal",
                    "variant": IconButton.FilledTonal
                },
                {
                    "name": "Outlined",
                    "variant": IconButton.Outlined
                }
            ]

            IconButton {
                required property var modelData

                objectName: iconRow.objectName + modelData.name
                variant: modelData.variant
                enabled: iconRow.buttonsEnabled
                checkable: iconRow.checkable
                text: qsTr("Bookmark")
                icon.name: "bookmark_border"
                selectedIcon: "bookmark"
                onClicked: ++root.clicks
            }
        }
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
            spacing: 8

            PageText {
                objectName: "clicksText"
                text: qsTr("Clicks: %1").arg(root.clicks)
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("TextButton")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                TextButton {
                    objectName: "textButton"
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                TextButton {
                    objectName: "textButtonDisabled"
                    enabled: false
                    text: qsTr("Label")
                }

                TextButton {
                    objectName: "textButtonIcon"
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                TextButton {
                    objectName: "textButtonIconDisabled"
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }

                TextButton {
                    objectName: "textButtonIconEnd"
                    text: qsTr("Label")
                    icon.name: "add"
                    iconAlignment: TextButton.End
                    onClicked: ++root.clicks
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("FilledButton")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                FilledButton {
                    objectName: "filledButton"
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "filledButtonDisabled"
                    enabled: false
                    text: qsTr("Label")
                }

                FilledButton {
                    objectName: "filledButtonIcon"
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "filledButtonIconDisabled"
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("FilledButton, tonal")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                FilledButton {
                    objectName: "tonalButton"
                    tonal: true
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "tonalButtonDisabled"
                    tonal: true
                    enabled: false
                    text: qsTr("Label")
                }

                FilledButton {
                    objectName: "tonalButtonIcon"
                    tonal: true
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                FilledButton {
                    objectName: "tonalButtonIconDisabled"
                    tonal: true
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("OutlinedButton")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                OutlinedButton {
                    objectName: "outlinedButton"
                    text: qsTr("Label")
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    objectName: "outlinedButtonDisabled"
                    enabled: false
                    text: qsTr("Label")
                }

                OutlinedButton {
                    objectName: "outlinedButtonIcon"
                    text: qsTr("Label")
                    icon.name: "add"
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    objectName: "outlinedButtonIconDisabled"
                    enabled: false
                    text: qsTr("Label")
                    icon.name: "add"
                }
            }

            // An outline and a label in a color of their own
            OutlinedButton {
                foregroundColor: Theme.colorScheme.error
                sideColor: Theme.colorScheme.error
                text: qsTr("Delete")
                onClicked: ++root.clicks
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("IconButton: Standard, Filled, FilledTonal, Outlined")
            }

            IconRow {
                objectName: "iconButton"
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("IconButton, disabled")
            }

            IconRow {
                objectName: "iconButtonDisabled"
                buttonsEnabled: false
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("IconButton, checkable (a toggle button)")
            }

            IconRow {
                objectName: "iconButtonToggle"
                checkable: true
            }
        }
    }
}
