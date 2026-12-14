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
                onClicked: actionsDialog.show()
            }

            TextButton {
                objectName: "iconButton"
                text: qsTr("Alert with an icon")
                onClicked: iconDialog.show()
            }

            TextButton {
                objectName: "plainButton"
                text: qsTr("Alert without actions")
                onClicked: plainDialog.show()
            }

            TextButton {
                objectName: "standardButton"
                text: qsTr("Dialog with standard buttons")
                onClicked: standardDialog.show()
            }

            TextButton {
                objectName: "notDismissibleButton"
                text: qsTr("Not dismissible")
                onClicked: notDismissibleDialog.show()
            }

            TextButton {
                objectName: "longButton"
                text: qsTr("Long title, stacked actions")
                onClicked: longDialog.show()
            }

            TextButton {
                objectName: "textInputButton"
                text: qsTr("Dialog with a text field")
                onClicked: textInputDialog.show()
            }

            PageText {
                objectName: "result"
                text: qsTr("Last result: %1").arg(root.lastResult)
            }
        }
    }

    OnDemand {
        id: actionsDialog

        sourceComponent: AlertDialog {
            id: actionsDialogPopup

            title: qsTr("Title")
            content: qsTr("Supporting text")
            onAccepted: root.lastResult = qsTr("accepted")
            onRejected: root.lastResult = qsTr("rejected")

            footer: DialogButtonBox {
                TextButton {
                    text: qsTr("Cancel")
                    onClicked: actionsDialogPopup.reject()
                }

                TextButton {
                    text: qsTr("OK")
                    onClicked: actionsDialogPopup.accept()
                }
            }
        }
    }

    OnDemand {
        id: iconDialog

        sourceComponent: AlertDialog {
            id: iconDialogPopup

            icon: "delete_outline"
            title: qsTr("Delete the file?")
            content: qsTr("It cannot be restored.")

            footer: DialogButtonBox {
                TextButton {
                    text: qsTr("Cancel")
                    onClicked: iconDialogPopup.reject()
                }

                TextButton {
                    text: qsTr("Open another")
                    onClicked: nestedDialog.show()
                }

                TextButton {
                    text: qsTr("Delete")
                    onClicked: iconDialogPopup.accept()
                }
            }
        }
    }

    OnDemand {
        id: nestedDialog

        sourceComponent: AlertDialog {
            title: qsTr("A dialog from a dialog")
            content: qsTr("Tap beside it or press Escape to go back.")
        }
    }

    // A text entered in a dialog, as an app's rename does: with the keyboard up the dialog
    // keeps above it (ViewInsets)
    OnDemand {
        id: textInputDialog

        sourceComponent: AlertDialog {
            id: textInputDialogPopup

            title: qsTr("Rename")
            onAccepted: root.lastResult = qsTr("saved")
            onRejected: root.lastResult = qsTr("rejected")
            // an empty field each time, as the original's, which makes a new dialog
            onAboutToShow: nameField.clear()

            contentContent: TextField {
                id: nameField

                objectName: "nameField"
                labelText: qsTr("Name")
                border: TextField.Outline
            }

            footer: DialogButtonBox {
                TextButton {
                    text: qsTr("Cancel")
                    onClicked: textInputDialogPopup.reject()
                }

                TextButton {
                    text: qsTr("Save")
                    onClicked: textInputDialogPopup.accept()
                }
            }
        }
    }

    OnDemand {
        id: plainDialog

        sourceComponent: AlertDialog {
            title: qsTr("Title")
            content: qsTr("Supporting text")
        }
    }

    OnDemand {
        id: standardDialog

        sourceComponent: Dialog {
            title: qsTr("Rename")
            standardButtons: Dialog.Cancel | Dialog.Ok
            onAccepted: root.lastResult = qsTr("accepted")
            onRejected: root.lastResult = qsTr("rejected")

            Label {
                text: qsTr("Content of the app's own")
            }
        }
    }

    OnDemand {
        id: notDismissibleDialog

        sourceComponent: AlertDialog {
            id: notDismissibleDialogPopup

            barrierDismissible: false
            title: qsTr("Not dismissible")
            content: qsTr("Only the button closes it.")

            footer: DialogButtonBox {
                TextButton {
                    text: qsTr("Close")
                    onClicked: notDismissibleDialogPopup.close()
                }
            }
        }
    }

    OnDemand {
        id: longDialog

        sourceComponent: AlertDialog {
            id: longDialogPopup

            title: qsTr("A title that is far too long for one line of a dialog")
            content: qsTr("The actions do not fit side by side and stand below each other.")

            footer: DialogButtonBox {
                TextButton {
                    text: qsTr("A first long action")
                    onClicked: longDialogPopup.close()
                }

                TextButton {
                    text: qsTr("Another long action")
                    onClicked: longDialogPopup.close()
                }

                TextButton {
                    text: qsTr("Third")
                    onClicked: longDialogPopup.close()
                }
            }
        }
    }
}
