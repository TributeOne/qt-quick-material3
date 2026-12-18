// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// The text field in its three decorations: the default underline, filled and outlined.
// Each with a label and a helper text, one with the error text that the switch at the top
// turns on, one with icons, one with a text before the input, one disabled, and a password
// field. The field without a label shows a hint. The second switch gives the fields the style's
// parts of a selection (Theme.StyleControls): the handles on Android, Fuchsia and iOS, the
// toolbar on Android and iOS, and the menu elsewhere, which a finger and a secondary click show.
// The third gives those parts the Material look on every platform (Theme.selectionLook).
Item {
    id: root

    property bool showError: false
    property bool styleControls: false
    // the style's parts in the Material look on every platform (Theme.selectionLook)
    property bool materialLook: false

    Theme.selectionControls: root.styleControls ? Theme.StyleControls : Theme.PlatformControls
    Theme.selectionLook: root.materialLook ? Theme.MaterialLook : Theme.PlatformLook

    // One decoration: a column of fields that differ in what they show
    component Decoration: ColumnLayout {
        id: decoration

        property bool fieldsFilled: false
        property int fieldsBorder: TextField.Underline

        spacing: 16

        TextField {
            objectName: decoration.objectName + "Label"
            Layout.fillWidth: true
            filled: decoration.fieldsFilled
            border: decoration.fieldsBorder
            labelText: qsTr("Label")
            helperText: qsTr("Supporting text")
        }

        TextField {
            objectName: decoration.objectName + "Error"
            Layout.fillWidth: true
            filled: decoration.fieldsFilled
            border: decoration.fieldsBorder
            labelText: qsTr("Label")
            helperText: qsTr("Supporting text")
            errorText: root.showError ? qsTr("Error text") : ""
        }

        TextField {
            objectName: decoration.objectName + "Icons"
            Layout.fillWidth: true
            filled: decoration.fieldsFilled
            border: decoration.fieldsBorder
            labelText: qsTr("Label")
            prefixIcon: "menu"
            suffixIcon: "close"
        }

        TextField {
            objectName: decoration.objectName + "Prefix"
            Layout.fillWidth: true
            filled: decoration.fieldsFilled
            border: decoration.fieldsBorder
            labelText: qsTr("Label")
            prefixText: "$ "
        }

        TextField {
            objectName: decoration.objectName + "Hint"
            Layout.fillWidth: true
            filled: decoration.fieldsFilled
            border: decoration.fieldsBorder
            placeholderText: qsTr("Hint")
        }

        TextField {
            objectName: decoration.objectName + "Password"
            Layout.fillWidth: true
            filled: decoration.fieldsFilled
            border: decoration.fieldsBorder
            labelText: qsTr("Password")
            echoMode: TextInput.Password
        }

        TextField {
            objectName: decoration.objectName + "Disabled"
            Layout.fillWidth: true
            filled: decoration.fieldsFilled
            border: decoration.fieldsBorder
            enabled: false
            labelText: qsTr("Label")
            text: qsTr("Input text")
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
                text: qsTr("Underline (the default)")
            }

            Decoration {
                objectName: "plain"
                Layout.fillWidth: true
            }

            PageText {
                Layout.topMargin: 16
                text: qsTr("Filled")
            }

            Decoration {
                objectName: "filled"
                Layout.fillWidth: true
                fieldsFilled: true
            }

            PageText {
                Layout.topMargin: 16
                text: qsTr("Outlined")
            }

            Decoration {
                objectName: "outlined"
                Layout.fillWidth: true
                fieldsBorder: TextField.Outline
            }
        }
    }
}
