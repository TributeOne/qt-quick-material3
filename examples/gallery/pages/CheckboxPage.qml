// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// CheckBox and CheckboxListTile. States: unchecked, checked, partially checked, disabled
// and with an error, each with a text beside it. Interactive: one check box that toggles
// and a tristate one that goes through its three values. List tiles with the check box at
// the end, which a switch disables as while saving; one with the check box at the start
// and no content padding, in a box as narrow as a dialog; one with a subtitle.
Item {
    id: root

    property bool saving: false

    // A heading over a section
    component Heading: PageText {
        Layout.topMargin: 16
        Layout.fillWidth: true
        font: root.Theme.textTheme.titleSmall.font
        wrapMode: Text.Wrap
    }

    // A check box with its text beside it. The style's CheckBox draws no label (the
    // source's has none): the text names the check box for assistive technology.
    component Labeled: RowLayout {
        id: labeled

        property alias checkBox: box
        property alias text: box.text

        Layout.fillWidth: true
        spacing: 8

        CheckBox {
            id: box
        }

        PageText {
            Layout.fillWidth: true
            text: box.text
            wrapMode: Text.Wrap
            // the check box has the text as its name
            Accessible.ignored: true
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
            spacing: 0

            Heading {
                Layout.topMargin: 0
                text: qsTr("States")
            }

            Labeled {
                objectName: "uncheckedBox"
                text: qsTr("Unchecked")
            }

            Labeled {
                objectName: "checkedBox"
                text: qsTr("Checked")
                checkBox.checked: true
            }

            Labeled {
                objectName: "partialBox"
                text: qsTr("Partially checked")
                checkBox.tristate: true
                checkBox.checkState: Qt.PartiallyChecked
            }

            Labeled {
                objectName: "disabledUncheckedBox"
                text: qsTr("Disabled, unchecked")
                checkBox.enabled: false
            }

            Labeled {
                objectName: "disabledCheckedBox"
                text: qsTr("Disabled, checked")
                checkBox.enabled: false
                checkBox.checked: true
            }

            Labeled {
                objectName: "errorUncheckedBox"
                text: qsTr("Error, unchecked")
                checkBox.isError: true
            }

            Labeled {
                objectName: "errorCheckedBox"
                text: qsTr("Error, checked")
                checkBox.isError: true
                checkBox.checked: true
            }

            Heading {
                text: qsTr("Interactive")
            }

            Labeled {
                id: toggling

                objectName: "togglingBox"
                text: toggling.checkBox.checked ? qsTr("Checked") : qsTr("Unchecked")
            }

            Labeled {
                id: cycling

                objectName: "cyclingBox"
                text: cycling.checkBox.checkState === Qt.Checked ? qsTr("Checked") : cycling.checkBox.checkState === Qt.PartiallyChecked ? qsTr("Partially checked") : qsTr("Unchecked")
                checkBox.tristate: true
            }

            Heading {
                text: qsTr("List tile, trailing")
            }

            CheckboxListTile {
                objectName: "aliceTile"
                Layout.fillWidth: true
                title: qsTr("Alice")
                enabled: !root.saving
            }

            CheckboxListTile {
                objectName: "bobTile"
                Layout.fillWidth: true
                title: qsTr("Bob")
                checked: true
                enabled: !root.saving
            }

            CheckboxListTile {
                objectName: "carolTile"
                Layout.fillWidth: true
                title: qsTr("Carol")
                enabled: !root.saving
            }

            // The style's Switch draws no label either
            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Switch {
                    id: savingSwitch

                    objectName: "savingSwitch"
                    text: qsTr("Saving")
                    checked: root.saving
                    onToggled: root.saving = savingSwitch.checked
                }

                PageText {
                    Layout.fillWidth: true
                    text: savingSwitch.text
                    wrapMode: Text.Wrap
                    Accessible.ignored: true
                }
            }

            Heading {
                text: qsTr("List tile, leading")
            }

            // As wide as a dialog's content
            Item {
                Layout.preferredWidth: 280
                Layout.preferredHeight: leadingTile.implicitHeight

                CheckboxListTile {
                    id: leadingTile

                    objectName: "leadingTile"
                    width: parent.width
                    controlAffinity: CheckboxListTile.Leading
                    // the app's contentPadding of zero
                    leftPadding: 0
                    rightPadding: 0
                    title: qsTr("Don't ask again")
                }
            }

            Heading {
                text: qsTr("List tile with subtitle")
            }

            CheckboxListTile {
                objectName: "subtitleTile"
                Layout.fillWidth: true
                title: qsTr("Downloads")
                subtitle: qsTr("Keep on this device")
                checked: true
            }
        }
    }
}
