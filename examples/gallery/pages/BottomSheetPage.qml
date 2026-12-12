// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// BottomSheet, and barrierColor of Dialog: a short sheet with a drag handle, a long one with
// a list that scrolls inside, a form, a sheet without a handle, one that is not draggable,
// one that a tap beside does not close, one with a dark scrim, and a dialog with the
// default scrim and with a dark one. Each section's button opens what its title says. The
// sections and their texts are fixed: a gallery of the original mirrors them.
Item {
    id: root

    // The scrim an app may choose in place of the default: black at 54 %
    readonly property color darkScrim: Qt.rgba(0, 0, 0, 0.54)

    // The three rows of the short sheets; a tap closes the sheet
    component ActionRows: ColumnLayout {
        id: rows

        required property BottomSheet sheet

        width: rows.sheet.availableWidth
        spacing: 0

        ListTile {
            Layout.fillWidth: true
            title: qsTr("Add to queue")
            onClicked: rows.sheet.close()

            leading: Icon {
                name: "queue_music"
            }
        }

        ListTile {
            Layout.fillWidth: true
            title: qsTr("Add to playlist")
            onClicked: rows.sheet.close()

            leading: Icon {
                name: "playlist_add"
            }
        }

        ListTile {
            Layout.fillWidth: true
            title: qsTr("Share")
            onClicked: rows.sheet.close()

            leading: Icon {
                name: "share"
            }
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

            SectionTitle {
                text: qsTr("Short sheet")
            }

            TextButton {
                text: qsTr("Short sheet")
                onClicked: shortSheet.open()
            }

            SectionTitle {
                text: qsTr("Long sheet")
            }

            TextButton {
                text: qsTr("Long sheet")
                onClicked: longSheet.open()
            }

            SectionTitle {
                text: qsTr("Form sheet")
            }

            TextButton {
                text: qsTr("Form sheet")
                onClicked: formSheet.open()
            }

            SectionTitle {
                text: qsTr("Without handle")
            }

            TextButton {
                text: qsTr("Without handle")
                onClicked: withoutHandleSheet.open()
            }

            SectionTitle {
                text: qsTr("Not draggable")
            }

            TextButton {
                text: qsTr("Not draggable")
                onClicked: notDraggableSheet.open()
            }

            SectionTitle {
                text: qsTr("Not dismissible")
            }

            TextButton {
                text: qsTr("Not dismissible")
                onClicked: notDismissibleSheet.open()
            }

            SectionTitle {
                text: qsTr("Dark scrim")
            }

            TextButton {
                text: qsTr("Dark scrim")
                onClicked: darkScrimSheet.open()
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("The default scrim is colorScheme.scrim at 32 %; black at 54 % is the app's value.")
            }

            SectionTitle {
                text: qsTr("Dialog scrim")
            }

            TextButton {
                text: qsTr("Default scrim")
                onClicked: defaultScrimDialog.open()
            }

            TextButton {
                text: qsTr("Black 54 % scrim")
                onClicked: darkScrimDialog.open()
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("The default scrim is colorScheme.scrim at 32 %; black at 54 % is the app's value.")
            }
        }
    }

    BottomSheet {
        id: shortSheet

        showDragHandle: true
        isScrollControlled: true
        useSafeArea: true

        ActionRows {
            sheet: shortSheet
        }
    }

    BottomSheet {
        id: longSheet

        showDragHandle: true
        isScrollControlled: true
        useSafeArea: true

        // A drag on the list scrolls it; a drag on the handle moves the sheet
        ListView {
            width: longSheet.availableWidth
            height: longSheet.availableHeight
            implicitHeight: contentHeight + bottomMargin
            // the last row ends above the home indicator, as in a ListView of the source
            // without a padding (flutter 3.47.9: widgets/scroll_view.dart:902-925)
            bottomMargin: root.Window.contentItem ? root.Window.contentItem.SafeArea.margins.bottom : 0
            clip: true
            model: 40
            delegate: ListTile {
                required property int index

                width: ListView.view.width
                title: qsTr("Playlist %1").arg(index + 1)
                // a row without a tap, as the counter gallery's
                interactive: false
            }
        }
    }

    BottomSheet {
        id: formSheet

        showDragHandle: true
        isScrollControlled: true

        // The sheet stays at the window's bottom edge, as the source's does; its content
        // pads itself with the keyboard's inset to stay above the keyboard, as content of
        // the source's sheet does with MediaQuery.viewInsetsOf(context).bottom
        ColumnLayout {
            id: form

            // ViewInsets.bottom as it comes, without an animation of its own, as a sheet's
            // content takes MediaQuery.viewInsetsOf(context).bottom in the source: the inset
            // itself follows the keyboard (frame by frame where an app feeds ViewInsets so,
            // in one step from Qt's input method otherwise)
            property real keyboardInset: ViewInsets.bottom

            width: formSheet.availableWidth
            spacing: 16

            Label {
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                text: qsTr("Edit info")
                font: Theme.textTheme.titleLarge.font
                lineHeight: Theme.textTheme.titleLarge.pixelLineHeight
            }

            TextField {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                labelText: qsTr("Title")
            }

            TextField {
                Layout.fillWidth: true
                Layout.leftMargin: 24
                Layout.rightMargin: 24
                labelText: qsTr("Artist")
            }

            FilledButton {
                Layout.alignment: Qt.AlignRight
                Layout.rightMargin: 24
                Layout.bottomMargin: 24 + form.keyboardInset
                text: qsTr("Save")
                onClicked: formSheet.close()
            }
        }
    }

    BottomSheet {
        id: withoutHandleSheet

        ActionRows {
            sheet: withoutHandleSheet
        }
    }

    BottomSheet {
        id: notDraggableSheet

        showDragHandle: true
        enableDrag: false

        ActionRows {
            sheet: notDraggableSheet
        }
    }

    BottomSheet {
        id: notDismissibleSheet

        isDismissible: false

        ColumnLayout {
            width: notDismissibleSheet.availableWidth

            PageText {
                Layout.margins: 24
                text: qsTr("Only the button closes it.")
            }

            TextButton {
                Layout.alignment: Qt.AlignRight
                Layout.rightMargin: 16
                Layout.bottomMargin: 16
                text: qsTr("Close")
                onClicked: notDismissibleSheet.close()
            }
        }
    }

    BottomSheet {
        id: darkScrimSheet

        showDragHandle: true
        isScrollControlled: true
        useSafeArea: true
        barrierColor: root.darkScrim

        ActionRows {
            sheet: darkScrimSheet
        }
    }

    component ReplaceDialog: Dialog {
        id: dialog

        title: qsTr("Replace the queue?")

        ColumnLayout {
            spacing: 8

            Label {
                text: qsTr("The songs in the queue are removed.")
            }

            // the app's row: leading box, no padding (as on the Checkbox page)
            CheckboxListTile {
                Layout.fillWidth: true
                controlAffinity: CheckboxListTile.Leading
                leftPadding: 0
                rightPadding: 0
                title: qsTr("Don't ask again")
            }
        }

        footer: DialogButtonBox {
            TextButton {
                text: qsTr("Cancel")
                onClicked: dialog.reject()
            }

            TextButton {
                text: qsTr("Replace")
                onClicked: dialog.accept()
            }
        }
    }

    ReplaceDialog {
        id: defaultScrimDialog
    }

    ReplaceDialog {
        id: darkScrimDialog

        barrierColor: root.darkScrim
    }
}
