// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SnackBar: the fixed bar with text, with an action and with a close icon, the floating
// bar, and a long action that gets a line of its own. Each bar lies at the bottom edge of
// the framed area, which stands for a screen.
Item {
    id: root

    property string lastEvent: qsTr("nothing yet")
    readonly property list<SnackBar> bars: [textBar, actionBar, closeBar, floatingBar, overflowBar]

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
                text: qsTr("Each button shows its bar; the others close first.")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 8

                // The labels, in the order of root.bars: the bars are declared further
                // down and are looked up when a button is clicked
                Repeater {
                    model: [qsTr("Text"), qsTr("Action"), qsTr("Close icon"), qsTr("Floating"), qsTr("Long action")]

                    delegate: OutlinedButton {
                        required property string modelData
                        required property int index

                        text: modelData
                        onClicked: root.show(root.bars[index])
                    }
                }
            }

            PageText {
                text: qsTr("Last event: %1").arg(root.lastEvent)
            }

            Rectangle {
                id: screen

                Layout.fillWidth: true
                Layout.maximumWidth: 420
                Layout.preferredHeight: 240
                color: Theme.colorScheme.surface
                border.width: 1
                border.color: Theme.colorScheme.outlineVariant

                SnackBar {
                    id: textBar

                    content: qsTr("Playlist saved")
                }

                SnackBar {
                    id: actionBar

                    content: qsTr("Track removed")
                    actionLabel: qsTr("Undo")
                    onActionPressed: root.lastEvent = qsTr("Undo pressed")
                }

                SnackBar {
                    id: closeBar

                    content: qsTr("Library updated")
                    showCloseIcon: true
                    Component.onCompleted: {
                        // the close icon has no name of its own: the app gives one
                        let item = closeBar.closeIconItem;
                        while (item && !(item instanceof IconButton))
                            item = item.parent;
                        if (item)
                            (item as IconButton).text = qsTr("Close");
                    }
                }

                SnackBar {
                    id: floatingBar

                    behavior: SnackBar.Floating
                    content: qsTr("Download finished")
                    actionLabel: qsTr("Open")
                    persist: false
                    onActionPressed: root.lastEvent = qsTr("Open pressed")
                }

                SnackBar {
                    id: overflowBar

                    content: qsTr("Connection to the server lost")
                    actionLabel: qsTr("Try again now")
                    showCloseIcon: true
                    onActionPressed: root.lastEvent = qsTr("Try again pressed")
                }
            }
        }
    }

    function show(bar: SnackBar) {
        for (const other of root.bars) {
            if (other !== bar)
                other.close();
        }
        bar.open();
    }
}
