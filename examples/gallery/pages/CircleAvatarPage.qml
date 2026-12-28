// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// CircleAvatar: with initials and an icon, with colors of its own, with images, with a size, a
// color and an image that a button changes over 200 ms, and in a list tile and a filter chip.
Item {
    id: root

    // Two small pictures of nothing: four fields, and a diamond
    readonly property url fields: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAADAAAAAgCAIAAADbtmxLAAAAR0lEQVR42u3OMREAIAwEwUiLDpRQIgphSMAAKdJR7MxV3/zGivWsmMvOjlb1LxAQEBAQEBDQJ6DMVnNEKyAgICAgICCgT0AXHRL2TOG/SmQAAAAASUVORK5CYII="
    readonly property url diamond: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAACAAAAAwCAIAAAD/zu84AAAAhUlEQVR42u3XywmAMBCE4SnMs0V4tpAUYGEpS8GbkLjZzY4IA3v+P/CxURSU1IEAAT8A1v1IHQECHlO35Zos4K6PGnDUhwz46nYD7rrRQKRuMRCsvxqI1/sGptQ7BmbVW8YXQPolYtxkxmPKeNEYq4Kx7BjrmnHgMI5MfbYIaAH6hRIgoJw/sPq76YVwQwAAAABJRU5ErkJggg=="

    property bool changed: false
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
                text: qsTr("With initials and an icon")
            }

            Row {
                spacing: 16

                CircleAvatar {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("AH")
                }

                CircleAvatar {
                    anchors.verticalCenter: parent.verticalCenter

                    Icon {
                        name: "person"
                    }
                }

                CircleAvatar {
                    anchors.verticalCenter: parent.verticalCenter
                    radius: 32
                    text: qsTr("BC")
                }

                CircleAvatar {
                    anchors.verticalCenter: parent.verticalCenter
                    radius: 14
                    text: qsTr("D")
                }
            }

            SectionTitle {
                text: qsTr("Own colors")
            }

            Row {
                id: colorRow

                spacing: 16

                CircleAvatar {
                    backgroundColor: colorRow.Theme.colorScheme.tertiaryContainer
                    text: qsTr("AH")
                }

                CircleAvatar {
                    foregroundColor: colorRow.Theme.colorScheme.error
                    text: qsTr("AH")
                }

                CircleAvatar {
                    backgroundColor: colorRow.Theme.colorScheme.primary
                    foregroundColor: colorRow.Theme.colorScheme.onPrimary

                    Icon {
                        name: "person"
                    }
                }
            }

            SectionTitle {
                text: qsTr("Images: below the text and over it")
            }

            Row {
                spacing: 16

                CircleAvatar {
                    backgroundImage: root.fields
                    foregroundColor: "#ffffff"
                    text: qsTr("AH")
                }

                CircleAvatar {
                    foregroundImage: root.diamond
                    text: qsTr("AH")
                }
            }

            SectionTitle {
                text: qsTr("A change takes 200 ms")
            }

            // as high as the larger one
            Item {
                Layout.preferredWidth: 80
                Layout.preferredHeight: 80

                CircleAvatar {
                    id: changing

                    objectName: "changingAvatar"
                    anchors.centerIn: parent
                    anchors.alignWhenCentered: false
                    radius: root.changed ? 40 : 20
                    backgroundColor: root.changed ? changing.Theme.colorScheme.tertiaryContainer : changing.Theme.colorScheme.primaryContainer
                    text: qsTr("AH")
                }
            }

            CircleAvatar {
                objectName: "changingImage"
                radius: 40
                backgroundImage: root.changed ? root.diamond : root.fields
            }

            OutlinedButton {
                objectName: "change"
                text: qsTr("Change")
                onClicked: root.changed = !root.changed
            }

            SectionTitle {
                text: qsTr("In a list tile and a chip")
            }

            ListTile {
                objectName: "tile"
                Layout.fillWidth: true
                title: qsTr("Ada")
                subtitle: qsTr("Taps: %1").arg(root.taps)
                onClicked: ++root.taps

                leading: CircleAvatar {
                    text: qsTr("A")
                }
            }

            Row {
                spacing: 8

                FilterChip {
                    text: qsTr("Ada")

                    avatar: CircleAvatar {
                        width: parent?.width ?? 0
                        height: width
                        text: qsTr("A")
                    }
                }

                FilterChip {
                    text: qsTr("Diamond")

                    avatar: CircleAvatar {
                        width: parent?.width ?? 0
                        height: width
                        foregroundImage: root.diamond
                    }
                }
            }
        }
    }
}
