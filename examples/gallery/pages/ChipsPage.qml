// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Chip, ActionChip, ChoiceChip and InputChip; the FilterChip has a page of its own. Chips that
// only show something, plain, with an avatar and with a delete button; chips that do something,
// counted below; chips of which one is chosen; chips for what the person put in, which can be
// selected and deleted; the elevated chips, the filter chip's too; and disabled ones. The chips
// of a section stand in a Wrap, 8 apart. A chip that is deleted goes, and the button below its
// section brings the deleted ones back.
Item {
    id: root

    property int taps: 0

    component Chips: Wrap {
        Layout.fillWidth: true
        spacing: 8
        runSpacing: 8
    }

    // Chips of which one is chosen
    component Choices: Chips {
        id: choices

        property list<string> labels: [qsTr("Day"), qsTr("Week"), qsTr("Month")]
        property bool elevated: false
        property string chosen: qsTr("Week")

        ButtonGroup {
            id: group
        }

        Repeater {
            model: choices.labels

            ChoiceChip {
                id: choice

                required property string modelData

                text: choice.modelData
                checked: choice.modelData === choices.chosen
                elevated: choices.elevated
                ButtonGroup.group: group
                onClicked: choices.chosen = choice.modelData
            }
        }
    }

    // Chips that go when they are deleted
    component Deleted: QtObject {
        id: deleted

        property list<string> labels

        function add(label: string) {
            deleted.labels = deleted.labels.concat([label]);
        }
    }

    Deleted {
        id: genres
    }

    Deleted {
        id: people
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

            SectionTitle {
                text: qsTr("Chips")
            }

            Chips {
                Chip {
                    text: qsTr("1973")
                }

                Chip {
                    text: qsTr("Album")

                    avatar: Icon {
                        name: "album"
                    }
                }
            }

            SectionTitle {
                text: qsTr("Chips that can be deleted")
            }

            Chips {
                Repeater {
                    model: [qsTr("Jazz"), qsTr("Rock"), qsTr("Classical")]

                    Chip {
                        id: genre

                        required property string modelData

                        text: genre.modelData
                        visible: genres.labels.indexOf(genre.modelData) < 0
                        deletable: true
                        onDeleted: genres.add(genre.modelData)
                    }
                }
            }

            TextButton {
                text: qsTr("Bring back the genres")
                onClicked: genres.labels = []
            }

            SectionTitle {
                text: qsTr("Action chips")
            }

            Chips {
                ActionChip {
                    text: qsTr("Play all")
                    onClicked: root.taps += 1

                    avatar: Icon {
                        name: "play_arrow"
                    }
                }

                ActionChip {
                    text: qsTr("Something like it")
                    tooltip: qsTr("Songs that go with this one")
                    onClicked: root.taps += 1
                }
            }

            Label {
                text: qsTr("Taps: %1").arg(root.taps)
            }

            SectionTitle {
                text: qsTr("Choice chips")
            }

            Choices {
                id: span
            }

            Label {
                text: qsTr("Chosen: %1").arg(span.chosen)
            }

            SectionTitle {
                text: qsTr("Input chips")
            }

            Chips {
                Repeater {
                    model: [qsTr("Ada"), qsTr("Grace"), qsTr("Alan")]

                    InputChip {
                        id: person

                        required property string modelData

                        text: person.modelData
                        visible: people.labels.indexOf(person.modelData) < 0
                        checkable: true
                        deletable: true
                        onDeleted: people.add(person.modelData)

                        avatar: Icon {
                            name: "person"
                        }
                    }
                }
            }

            TextButton {
                text: qsTr("Bring back the people")
                onClicked: people.labels = []
            }

            SectionTitle {
                text: qsTr("Elevated")
            }

            Chips {
                ActionChip {
                    text: qsTr("Share")
                    elevated: true
                    onClicked: root.taps += 1

                    avatar: Icon {
                        name: "share"
                    }
                }

                FilterChip {
                    text: qsTr("On this device")
                    elevated: true
                }
            }

            Choices {
                elevated: true
            }

            SectionTitle {
                text: qsTr("Disabled")
            }

            Chips {
                enabled: false

                ActionChip {
                    text: qsTr("Shuffle")

                    avatar: Icon {
                        name: "shuffle"
                    }
                }

                ActionChip {
                    text: qsTr("Download")
                    elevated: true
                }

                ChoiceChip {
                    text: qsTr("Year")
                    checked: true
                }

                InputChip {
                    text: qsTr("Edsger")
                    deletable: true
                }
            }
        }
    }
}
