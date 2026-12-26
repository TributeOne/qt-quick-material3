// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// FloatingActionButton over a list, at the place the source's Scaffold gives it: 16 from the
// edges, above the window's lower inset. A tap on it opens a fixed SnackBar, which moves it
// up. In the list's header the button with a label alone, disabled, which looks the same, and
// the regular, the small and the large button side by side.
Item {
    id: root

    property int taps: 0

    ListView {
        id: list

        anchors.fill: parent
        clip: true
        // the last row can be scrolled out from under the button
        bottomMargin: 88 + root.SafeArea.margins.bottom
        model: 30

        header: ColumnLayout {
            width: list.width
            spacing: 8

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("A label alone")
            }

            FloatingActionButton {
                objectName: "labelButton"
                Layout.leftMargin: 16
                text: qsTr("Label")
                onClicked: ++root.taps
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Disabled")
            }

            FloatingActionButton {
                objectName: "disabledButton"
                Layout.leftMargin: 16
                enabled: false
                icon.name: "add"
                text: qsTr("Label")
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Regular, small and large")
            }

            RowLayout {
                Layout.leftMargin: 16
                spacing: 16

                FloatingActionButton {
                    objectName: "regularButton"
                    type: FloatingActionButton.Regular
                    icon.name: "add"
                    onClicked: ++root.taps
                }

                FloatingActionButton {
                    objectName: "smallButton"
                    type: FloatingActionButton.Small
                    icon.name: "add"
                    onClicked: ++root.taps
                }

                FloatingActionButton {
                    objectName: "largeButton"
                    type: FloatingActionButton.Large
                    icon.name: "add"
                    onClicked: ++root.taps
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Over a list")
            }

            PageText {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Taps: %1").arg(root.taps)
            }
        }

        delegate: ListTile {
            required property int index

            width: ListView.view.width
            interactive: false
            title: qsTr("Row %1").arg(index + 1)
        }
    }

    FloatingActionButton {
        objectName: "floatingButton"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 16 + parent.SafeArea.margins.right
        anchors.bottomMargin: 16 + Math.max(parent.SafeArea.margins.bottom, bar.height)
        icon.name: "add"
        text: qsTr("Create")
        onClicked: {
            ++root.taps;
            if (!bar.visible)
                bar.open();
        }
    }

    SnackBar {
        id: bar

        content: qsTr("Created")
    }
}
