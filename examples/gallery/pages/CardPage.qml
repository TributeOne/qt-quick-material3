// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// Card: around a text, with a padding of its own; around list tiles, whose ink lies on the
// card; one with another color, elevation, radius and margin; and the filled and the outlined
// card. A tap on the text's card does nothing: a card takes none.
Item {
    id: root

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
            spacing: 0

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("With a text")
            }

            Card {
                objectName: "textCard"
                Layout.fillWidth: true
                padding: 16

                PageText {
                    width: parent.width
                    text: qsTr("A surface with rounded corners and a low shadow around what belongs together.")
                    wrapMode: Text.Wrap
                }
            }

            SectionTitle {
                text: qsTr("With list tiles")
            }

            Card {
                objectName: "tilesCard"
                Layout.fillWidth: true

                Column {
                    width: parent.width

                    ListTile {
                        width: parent.width
                        title: qsTr("Album")
                        subtitle: qsTr("With the tracks of each")
                        onClicked: ++root.taps

                        leading: Icon {
                            name: "album"
                        }
                    }

                    ListTile {
                        width: parent.width
                        title: qsTr("Artist")
                        onClicked: ++root.taps

                        leading: Icon {
                            name: "person"
                        }
                    }
                }
            }

            PageText {
                objectName: "taps"
                text: qsTr("Taps: %1").arg(root.taps)
            }

            SectionTitle {
                text: qsTr("Another color, elevation, radius and margin")
            }

            Card {
                id: ownCard

                objectName: "ownCard"
                Layout.fillWidth: true
                color: ownCard.Theme.colorScheme.secondaryContainer
                elevation: 6
                radius: 28
                margin: 12
                padding: 16

                PageText {
                    width: parent.width
                    text: qsTr("Elevation 6")
                    color: ownCard.Theme.colorScheme.onSecondaryContainer
                }
            }

            SectionTitle {
                text: qsTr("Filled")
            }

            Card {
                objectName: "filledCard"
                Layout.fillWidth: true
                variant: Card.Filled
                padding: 16

                PageText {
                    width: parent.width
                    text: qsTr("A stronger color and no shadow.")
                    wrapMode: Text.Wrap
                }
            }

            SectionTitle {
                text: qsTr("Outlined")
            }

            Card {
                objectName: "outlinedCard"
                Layout.fillWidth: true
                variant: Card.Outlined

                Column {
                    width: parent.width

                    ListTile {
                        width: parent.width
                        title: qsTr("Playlist")
                        onClicked: ++root.taps

                        leading: Icon {
                            name: "queue_music"
                        }
                    }

                    ListTile {
                        width: parent.width
                        title: qsTr("History")
                        onClicked: ++root.taps

                        leading: Icon {
                            name: "history"
                        }
                    }
                }
            }
        }
    }
}
