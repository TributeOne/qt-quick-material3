// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Dialog, AlertDialog and DialogButtonBox: an alert with two actions, one with an icon,
// one without actions, a dialog with standard buttons, one that a tap beside does not
// close, a title that wraps, actions that do not fit side by side, a dialog opened from a
// dialog, and one with a text field.
Item {
    id: root

    property string lastResult: qsTr("none")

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
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("Each button opens a dialog.")
            }

            TextButton {
                objectName: "actionsButton"
                text: qsTr("Alert with actions")
                onClicked: actionsDialog.open()
            }

            TextButton {
                objectName: "iconButton"
                text: qsTr("Alert with an icon")
                onClicked: iconDialog.open()
            }

            TextButton {
                objectName: "plainButton"
                text: qsTr("Alert without actions")
                onClicked: plainDialog.open()
            }

            TextButton {
                objectName: "standardButton"
                text: qsTr("Dialog with standard buttons")
                onClicked: standardDialog.open()
            }

            TextButton {
                objectName: "notDismissibleButton"
                text: qsTr("Not dismissible")
                onClicked: notDismissibleDialog.open()
            }

            TextButton {
                objectName: "longButton"
                text: qsTr("Long title, stacked actions")
                onClicked: longDialog.open()
            }

            TextButton {
                objectName: "textInputButton"
                text: qsTr("Dialog with a text field")
                onClicked: textInputDialog.open()
            }

            PageText {
                objectName: "result"
                text: qsTr("Last result: %1").arg(root.lastResult)
            }
        }
    }

    AlertDialog {
        id: actionsDialog

        title: qsTr("Title")
        content: qsTr("Supporting text")
        onAccepted: root.lastResult = qsTr("accepted")
        onRejected: root.lastResult = qsTr("rejected")

        footer: DialogButtonBox {
            TextButton {
                text: qsTr("Cancel")
                onClicked: actionsDialog.reject()
            }

            TextButton {
                text: qsTr("OK")
                onClicked: actionsDialog.accept()
            }
        }
    }

    AlertDialog {
        id: iconDialog

        icon: "delete_outline"
        title: qsTr("Delete the file?")
        content: qsTr("It cannot be restored.")

        footer: DialogButtonBox {
            TextButton {
                text: qsTr("Cancel")
                onClicked: iconDialog.reject()
            }

            TextButton {
                text: qsTr("Open another")
                onClicked: nestedDialog.open()
            }

            TextButton {
                text: qsTr("Delete")
                onClicked: iconDialog.accept()
            }
        }
    }

    AlertDialog {
        id: nestedDialog

        title: qsTr("A dialog from a dialog")
        content: qsTr("Tap beside it or press Escape to go back.")
    }

    // A text entered in a dialog, as an app's rename does: with the keyboard up the dialog
    // keeps above it (ViewInsets)
    Dialog {
        id: textInputDialog

        title: qsTr("Rename")
        onAccepted: root.lastResult = qsTr("saved")
        onRejected: root.lastResult = qsTr("rejected")

        TextField {
            objectName: "nameField"
            anchors.left: parent.left
            anchors.right: parent.right
            labelText: qsTr("Name")
            border: TextField.Outline
        }

        footer: DialogButtonBox {
            TextButton {
                text: qsTr("Cancel")
                onClicked: textInputDialog.reject()
            }

            TextButton {
                text: qsTr("Save")
                onClicked: textInputDialog.accept()
            }
        }
    }

    AlertDialog {
        id: plainDialog

        title: qsTr("Title")
        content: qsTr("Supporting text")
    }

    Dialog {
        id: standardDialog

        title: qsTr("Rename")
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: root.lastResult = qsTr("accepted")
        onRejected: root.lastResult = qsTr("rejected")

        Label {
            text: qsTr("Content of the app's own")
        }
    }

    AlertDialog {
        id: notDismissibleDialog

        barrierDismissible: false
        title: qsTr("Not dismissible")
        content: qsTr("Only the button closes it.")

        footer: DialogButtonBox {
            TextButton {
                text: qsTr("Close")
                onClicked: notDismissibleDialog.close()
            }
        }
    }

    AlertDialog {
        id: longDialog

        title: qsTr("A title that is far too long for one line of a dialog")
        content: qsTr("The actions do not fit side by side and stand below each other.")

        footer: DialogButtonBox {
            TextButton {
                text: qsTr("A first long action")
                onClicked: longDialog.close()
            }

            TextButton {
                text: qsTr("Another long action")
                onClicked: longDialog.close()
            }

            TextButton {
                text: qsTr("Third")
                onClicked: longDialog.close()
            }
        }
    }
}
