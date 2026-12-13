// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// ListTile and SwitchListTile: tiles of one, two and three lines, with icons before and
// after the texts, selected, disabled and dimmed, one with texts at its sides, one in colors of the app, one that only shows
// something, one with buttons as its subtitle, one with a drag handle, and one with a
// switch. A tap on the selectable tile selects it; a tap on the switch tile toggles its
// switch. A tile that does nothing on a tap is not interactive: the source gives a tile
// without onTap no feedback.
// Below them the style's ItemDelegate: with a text, with an icon, highlighted (a tap
// changes it), disabled, and one with content of its own.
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
                interactive: false
                title: qsTr("One line")
            }

            ListTile {
                objectName: "twoLineTile"
                Layout.fillWidth: true
                interactive: false
                title: qsTr("Two lines")
                subtitle: qsTr("Supporting text")
            }

            ListTile {
                objectName: "threeLineTile"
                Layout.fillWidth: true
                interactive: false
                isThreeLine: true
                title: qsTr("Three lines")
                subtitle: qsTr("Supporting text\nSecond line")
            }

            ListTile {
                objectName: "iconsTile"
                Layout.fillWidth: true
                interactive: false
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
                title: qsTr("Selectable")
                subtitle: qsTr("Tap to change")
                onClicked: selectableTile.selected = !selectableTile.selected

                leading: Icon {
                    name: "bookmark_border"
                }
            }

            ListTile {
                objectName: "denseTile"
                Layout.fillWidth: true
                interactive: false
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

            ListTile {
                objectName: "dimmedTile"
                Layout.fillWidth: true
                // looks disabled, and the button in it works
                dimmed: true
                title: qsTr("Dimmed")
                subtitle: qsTr("The button works")

                trailing: IconButton {
                    text: qsTr("Remove")
                    icon.name: "delete"
                }
            }

            ListTile {
                objectName: "labelsTile"
                Layout.fillWidth: true
                interactive: false
                title: qsTr("Texts at the sides")

                leading: Label {
                    text: "12"
                }
                trailing: Label {
                    text: "3:20"
                }
            }

            ListTile {
                id: deleteTile

                objectName: "deleteTile"
                Layout.fillWidth: true
                title: qsTr("Delete")
                // the colors of the app for the texts and the icons
                textColor: deleteTile.Theme.colorScheme.error
                iconColor: deleteTile.Theme.colorScheme.error

                leading: Icon {
                    name: "delete"
                }
            }

            ListTile {
                objectName: "detailTile"
                Layout.fillWidth: true
                // a row that only shows something: no tap, no state, enabled colors
                interactive: false
                title: qsTr("Format")
                subtitle: qsTr("Lossless, 24-bit")
            }

            ListTile {
                objectName: "buttonsTile"
                Layout.fillWidth: true
                interactive: false
                title: qsTr("With buttons")

                // items in place of the subtitle: a row of buttons, placed by the baseline
                // of its first label (the style's buttons set no baselineOffset)
                subtitleContent: Row {
                    baselineOffset: replyButton.y + replyButton.contentItem.y + replyButton.labelItem.y + replyButton.labelItem.baselineOffset
                    spacing: 8

                    TextButton {
                        id: replyButton

                        text: qsTr("Reply")
                    }

                    TextButton {
                        text: qsTr("Archive")
                    }
                }
            }

            ListTile {
                objectName: "reorderTile"
                Layout.fillWidth: true
                interactive: false
                title: qsTr("Reorder")
                subtitle: qsTr("A handle at the end")

                trailing: Icon {
                    name: "drag_handle"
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

            ItemDelegate {
                objectName: "textDelegate"
                Layout.fillWidth: true
                text: qsTr("Item delegate")
            }

            ItemDelegate {
                objectName: "iconDelegate"
                Layout.fillWidth: true
                text: qsTr("With an icon")
                icon.name: "inbox"
            }

            ItemDelegate {
                id: highlightedDelegate

                objectName: "highlightedDelegate"
                Layout.fillWidth: true
                highlighted: true
                text: highlightedDelegate.highlighted ? qsTr("Highlighted") : qsTr("Not highlighted")
                icon.name: "star_border"
                onClicked: highlightedDelegate.highlighted = !highlightedDelegate.highlighted
            }

            ItemDelegate {
                objectName: "disabledDelegate"
                Layout.fillWidth: true
                enabled: false
                text: qsTr("Disabled")
                icon.name: "inbox"
            }

            ItemDelegate {
                id: ownContentDelegate

                objectName: "ownContentDelegate"
                Layout.fillWidth: true

                // Content of its own reads enabled and highlighted itself
                contentItem: RowLayout {
                    spacing: 16

                    Rectangle {
                        Layout.preferredWidth: 40
                        Layout.preferredHeight: 40
                        radius: 4
                        color: ownContentDelegate.Theme.colorScheme.secondaryContainer
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Own content")
                            elide: Text.ElideRight
                            font: ownContentDelegate.Theme.textTheme.bodyLarge.font
                            lineHeight: ownContentDelegate.Theme.textTheme.bodyLarge.pixelLineHeight
                            color: ownContentDelegate.highlighted ? ownContentDelegate.Theme.colorScheme.primary : ownContentDelegate.Theme.colorScheme.onSurface
                        }

                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Two labels and a button")
                            elide: Text.ElideRight
                            color: ownContentDelegate.Theme.colorScheme.onSurfaceVariant
                        }
                    }

                    IconButton {
                        text: qsTr("More")
                        icon.name: "more_vert"
                    }
                }
            }
        }
    }
}
