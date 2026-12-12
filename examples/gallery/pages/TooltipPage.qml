// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Tooltip: on icon buttons, on menu buttons (the default "Show menu" and an own one),
// around a button and a bare icon, near the left and right edges and at the end of the
// page, where it shows above its target, with a long message that wraps, and with the
// trigger mode tap. A mouse shows a tooltip by resting on its target; a finger by a long
// press, or by a tap in the last section.
Item {
    id: root

    Flickable {
        id: flickable

        anchors.fill: parent
        contentHeight: Math.max(content.implicitHeight + 32, flickable.height)
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            height: flickable.contentHeight - 32
            spacing: 8

            SectionTitle {
                text: qsTr("Icon buttons")
            }

            Row {
                spacing: 8

                IconButton {
                    icon.name: "play_arrow"
                    tooltip: qsTr("Play")
                }

                IconButton {
                    icon.name: "shuffle"
                    tooltip: qsTr("Shuffle")
                }

                IconButton {
                    icon.name: "settings"
                    tooltip: qsTr("Settings")
                }
            }

            SectionTitle {
                text: qsTr("Menu button")
            }

            Row {
                spacing: 8

                PopupMenuButton {
                    MenuItem {
                        text: qsTr("Rename")
                    }

                    MenuItem {
                        text: qsTr("Delete")
                    }
                }

                PopupMenuButton {
                    tooltip: qsTr("More")

                    MenuItem {
                        text: qsTr("Rename")
                    }

                    MenuItem {
                        text: qsTr("Delete")
                    }
                }
            }

            SectionTitle {
                text: qsTr("Around a widget")
            }

            Row {
                spacing: 24

                OutlinedButton {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Later by 0.5 s")

                    Tooltip {
                        message: qsTr("Plays the lyrics half a second later")
                    }
                }

                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: "check_circle"
                    color: Theme.colorScheme.primary

                    Tooltip {
                        message: qsTr("Matched")
                    }
                }
            }

            SectionTitle {
                text: qsTr("Near the edges")
            }

            RowLayout {
                Layout.fillWidth: true

                IconButton {
                    icon.name: "first_page"
                    tooltip: qsTr("Left edge")
                }

                Item {
                    Layout.fillWidth: true
                }

                IconButton {
                    icon.name: "last_page"
                    tooltip: qsTr("Right edge")
                }
            }

            SectionTitle {
                text: qsTr("Long message")
            }

            IconButton {
                icon.name: "info_outline"
                tooltip: qsTr("This tooltip carries a long message that does not fit on one line, so it wraps inside the tooltip and the tooltip grows as wide as the window.")
            }

            SectionTitle {
                text: qsTr("Trigger tap")
            }

            Icon {
                name: "help_outline"
                color: Theme.colorScheme.onSurfaceVariant

                Tooltip {
                    message: qsTr("Shown by a tap")
                    triggerMode: Tooltip.Tap
                }
            }

            // The rest of the page, so that the last button lies at its end, where its
            // tooltip has no room below it (Near the edges)
            Item {
                Layout.fillHeight: true
            }

            IconButton {
                icon.name: "vertical_align_bottom"
                tooltip: qsTr("Bottom of the page")
            }
        }
    }
}
