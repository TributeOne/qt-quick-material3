// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// Text fields of several lines: two that grow with their text up to four lines and then scroll
// it, with an underline and filled, and an outlined one that has a height of its own, with a
// hint and the error text that the switch at the top turns on. The second switch gives the
// fields the style's parts of a selection (Theme.StyleControls), and the third their Material
// look (Theme.selectionLook), as on the Text Field page.
Item {
    id: root

    property bool showError: false
    property bool styleControls: false
    // the style's parts in the Material look on every platform (Theme.selectionLook)
    property bool materialLook: false
    // twelve lines, more than the field with a height of its own shows
    readonly property string longText: Array.from({
        length: 12
    }, (_, i) => qsTr("Line %1").arg(i + 1)).join("\n")

    Theme.selectionControls: root.styleControls ? Theme.StyleControls : Theme.PlatformControls
    Theme.selectionLook: root.materialLook ? Theme.MaterialLook : Theme.PlatformLook

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        bottomMargin: ViewInsets.bottom
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            spacing: 8

            // The style's Switch draws no label (the source's has none): the text beside it
            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Switch {
                    id: errorSwitch

                    objectName: "errorSwitch"
                    text: qsTr("Show the error")
                    checked: root.showError
                    onToggled: root.showError = checked
                }

                PageText {
                    Layout.fillWidth: true
                    text: errorSwitch.text
                    wrapMode: Text.Wrap
                    // the switch has the text as its name
                    Accessible.ignored: true
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Switch {
                    id: controlsSwitch

                    objectName: "controlsSwitch"
                    text: qsTr("The style's selection controls")
                    checked: root.styleControls
                    onToggled: root.styleControls = checked
                }

                PageText {
                    Layout.fillWidth: true
                    text: controlsSwitch.text
                    wrapMode: Text.Wrap
                    // the switch has the text as its name
                    Accessible.ignored: true
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Switch {
                    id: lookSwitch

                    objectName: "lookSwitch"
                    text: qsTr("Material look")
                    // only the style's controls have a look to choose
                    enabled: root.styleControls
                    checked: root.materialLook
                    onToggled: root.materialLook = checked
                }

                PageText {
                    Layout.fillWidth: true
                    text: lookSwitch.text
                    wrapMode: Text.Wrap
                    // the switch has the text as its name
                    Accessible.ignored: true
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("Up to four lines")
            }

            MultilineTextField {
                objectName: "plain"
                Layout.fillWidth: true
                labelText: qsTr("Label")
                helperText: qsTr("Supporting text")
                errorText: root.showError ? qsTr("Error text") : ""
                maxLines: 4
            }

            MultilineTextField {
                objectName: "filled"
                Layout.fillWidth: true
                Layout.topMargin: 8
                filled: true
                labelText: qsTr("Label")
                maxLines: 4
                text: qsTr("Input text that goes on until the line is full, and then on the next one")
            }

            PageText {
                Layout.topMargin: 16
                text: qsTr("With a height of its own")
            }

            MultilineTextField {
                objectName: "page"
                Layout.fillWidth: true
                Layout.preferredHeight: 200
                border: TextField.Outline
                placeholderText: qsTr("One thought per line")
                errorText: root.showError ? qsTr("Error text") : ""
                text: root.longText
            }
        }
    }
}
