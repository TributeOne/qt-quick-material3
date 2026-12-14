// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SnackBarMessenger: messages that wait for each other at the bottom edge of the framed area,
// which stands for a screen, and the ways to end them. Each message is numbered; what became of it
// is written below the buttons. The switch holds the time of the message that is shown.
Item {
    id: root

    property int count: 0
    property string lastClosed: qsTr("none")

    function show(properties: var): void {
        ++root.count;
        properties.content = properties.content.arg(root.count);
        messenger.showSnackBar(properties);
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

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("Messages wait until the one before has left.")
            }

            Wrap {
                Layout.fillWidth: true
                spacing: 8
                runSpacing: 8

                OutlinedButton {
                    text: qsTr("Message")
                    onClicked: root.show({
                        "content": qsTr("Message %1")
                    })
                }

                OutlinedButton {
                    text: qsTr("With an action")
                    onClicked: root.show({
                        "content": qsTr("Message %1"),
                        "actionLabel": qsTr("Undo"),
                        "behavior": SnackBar.Floating
                    })
                }

                OutlinedButton {
                    text: qsTr("Hide and show")
                    onClicked: {
                        messenger.hideCurrentSnackBar();
                        root.show({
                            "content": qsTr("Message %1")
                        });
                    }
                }

                OutlinedButton {
                    text: qsTr("Hide")
                    onClicked: messenger.hideCurrentSnackBar()
                }

                OutlinedButton {
                    text: qsTr("Remove")
                    onClicked: messenger.removeCurrentSnackBar()
                }

                OutlinedButton {
                    text: qsTr("Clear")
                    onClicked: messenger.clearSnackBars()
                }
            }

            SwitchListTile {
                id: hold

                Layout.fillWidth: true
                title: qsTr("Hold the time")
            }

            PageText {
                objectName: "closed"
                text: qsTr("Last closed: %1").arg(root.lastClosed)
            }

            Rectangle {
                id: screen

                Layout.fillWidth: true
                Layout.maximumWidth: 420
                Layout.preferredHeight: 240
                color: Theme.colorScheme.surface
                border.width: 1
                border.color: Theme.colorScheme.outlineVariant

                SnackBarMessenger {
                    id: messenger

                    onClosed: (handle, reason) => root.lastClosed = qsTr("%1, %2").arg(handle).arg(["action", "close", "hide", "remove", "timeout"][reason])

                    Binding {
                        target: messenger.snackBar
                        property: "paused"
                        value: hold.checked
                    }
                }
            }
        }
    }
}
