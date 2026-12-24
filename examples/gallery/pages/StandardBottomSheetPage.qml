// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// StandardBottomSheet with a DraggableScrollableSheet inside: a sheet that stands at the
// bottom of the page, one row high, and is pulled up to the whole height of the page, where
// it snaps; the two buttons in its first row move it up and down. The page behind it stays
// usable: its button counts its taps. The texts are fixed: a gallery of the original mirrors
// them.
Item {
    id: root

    property int taps: 0
    // The sheet at rest is as high as its first row, as a share of the page's height
    readonly property real lowSize: root.height > 0 ? Math.min(1, firstRow.height / root.height) : 0.1

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        PageText {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: qsTr("A finger drags the sheet at the bottom, and so do two fingers on a touchpad; a pressed mouse does not. The arrows in the sheet move it too.")
        }

        TextButton {
            text: qsTr("Tap the page")
            onClicked: ++root.taps
        }

        PageText {
            text: qsTr("Taps: %1").arg(root.taps)
        }
    }

    StandardBottomSheet {
        id: sheet

        anchors.fill: parent

        DraggableScrollableSheet {
            id: draggable

            expand: false
            snap: true
            initialChildSize: root.lowSize
            minChildSize: root.lowSize

            // The rows from the top; what the sheet is too low for is not drawn
            Item {
                width: draggable.availableWidth
                height: draggable.availableHeight
                clip: true

                Column {
                    width: parent.width

                    ListTile {
                        id: firstRow

                        width: parent.width
                        title: qsTr("Bottom sheet")
                        interactive: false

                        trailing: Row {
                            IconButton {
                                tooltip: qsTr("Pull up")
                                icon.name: "keyboard_arrow_up"
                                onClicked: draggable.animateTo(draggable.maxChildSize, Durations.medium2, Easings.standard)
                            }

                            IconButton {
                                tooltip: qsTr("Pull down")
                                icon.name: "keyboard_arrow_down"
                                onClicked: draggable.animateTo(draggable.minChildSize, Durations.medium2, Easings.standard)
                            }
                        }
                    }

                    Repeater {
                        model: 5

                        ListTile {
                            required property int index

                            width: parent.width
                            title: qsTr("Item %1").arg(index + 1)
                            interactive: false
                        }
                    }
                }
            }
        }
    }
}
