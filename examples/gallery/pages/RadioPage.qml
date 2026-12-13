// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// RadioButton and RadioListTile. States: off, on and disabled, each with a text beside it. A
// group of three radio buttons over three rows; list tiles with the radio button at the start,
// one with a subtitle, and one with it at the end and an icon before it. Last, tiles of which
// the app's model chooses one: a second after the tap, or not at all while a switch refuses.
Item {
    id: root

    // A radio button with its text beside it. The style's RadioButton draws no label (the
    // source's has none): the text names it for assistive technology.
    component Labeled: RowLayout {
        id: labeled

        property alias radio: button
        property alias text: button.text

        Layout.fillWidth: true
        spacing: 8

        RadioButton {
            id: button
        }

        PageText {
            Layout.fillWidth: true
            text: button.text
            wrapMode: Text.Wrap
            // the radio button has the text as its name
            Accessible.ignored: true
        }
    }

    ButtonGroup {
        id: sizes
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
            spacing: 0

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("States")
            }

            Labeled {
                objectName: "off"
                text: qsTr("Off")
            }

            Labeled {
                objectName: "on"
                text: qsTr("On")
                radio.checked: true
            }

            Labeled {
                objectName: "disabledOff"
                text: qsTr("Disabled, off")
                radio.enabled: false
            }

            Labeled {
                objectName: "disabledOn"
                text: qsTr("Disabled, on")
                radio.enabled: false
                radio.checked: true
            }

            SectionTitle {
                text: qsTr("Group")
            }

            Repeater {
                model: [qsTr("Small"), qsTr("Medium"), qsTr("Large")]

                Labeled {
                    id: size

                    required property string modelData

                    objectName: "size"
                    text: size.modelData
                    radio.ButtonGroup.group: sizes
                }
            }

            PageText {
                objectName: "chosenSize"
                text: qsTr("Chosen: %1").arg(sizes.checkedButton?.text ?? qsTr("none"))
            }

            SectionTitle {
                text: qsTr("List tiles")
            }

            Column {
                Layout.fillWidth: true

                RadioListTile {
                    objectName: "albumTile"
                    width: parent.width
                    title: qsTr("Album")
                    checked: true
                }

                RadioListTile {
                    objectName: "artistTile"
                    width: parent.width
                    title: qsTr("Artist")
                    subtitle: qsTr("With the albums of each")
                }

                RadioListTile {
                    objectName: "recentTile"
                    width: parent.width
                    controlAffinity: RadioListTile.Trailing
                    title: qsTr("Recently added")
                    secondary: Icon {
                        name: "schedule"
                    }
                }
            }

            SectionTitle {
                text: qsTr("The app's model chooses")
            }

            Column {
                id: quality

                property int chosen: 0
                property int asked: -1

                Layout.fillWidth: true

                Timer {
                    id: answer

                    interval: 1000
                    onTriggered: {
                        if (!refusing.checked)
                            quality.chosen = quality.asked;
                        quality.asked = -1;
                    }
                }

                Repeater {
                    model: [qsTr("Low"), qsTr("Normal"), qsTr("High")]

                    RadioListTile {
                        id: tile

                        required property string modelData
                        required property int index

                        objectName: "qualityTile"
                        width: quality.width
                        title: tile.modelData
                        checkable: false
                        autoExclusive: false
                        checked: quality.chosen === tile.index
                        onClicked: {
                            quality.asked = tile.index;
                            answer.restart();
                        }
                    }
                }
            }

            // The style's Switch draws no label either
            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Switch {
                    id: refusing

                    objectName: "refusing"
                    text: qsTr("Refuse")
                }

                PageText {
                    Layout.fillWidth: true
                    text: refusing.text
                    wrapMode: Text.Wrap
                    Accessible.ignored: true
                }
            }
        }
    }
}
