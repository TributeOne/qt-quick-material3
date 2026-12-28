// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// Drawer: one at the start, one at the end, and one that a tap beside does not close. Each
// section's button opens what its title says; the first one also comes with a drag from the
// window's edge, on the platforms where drawers are dragged. The sections and their texts are
// the same in the counter gallery.
Item {
    id: root

    property string lastChoice: qsTr("none")

    // The rows of a drawer; a tap closes it
    component Rows: ColumnLayout {
        id: rows

        required property Drawer drawer

        width: rows.drawer.availableWidth
        spacing: 0

        Repeater {
            model: [
                {
                    title: qsTr("Songs"),
                    icon: "library_music"
                },
                {
                    title: qsTr("Albums"),
                    icon: "album"
                },
                {
                    title: qsTr("Artists"),
                    icon: "person"
                }
            ]

            ListTile {
                id: row

                required property var modelData

                Layout.fillWidth: true
                title: row.modelData.title
                onClicked: {
                    root.lastChoice = row.modelData.title;
                    rows.drawer.close();
                }

                leading: Icon {
                    name: row.modelData.icon
                }
            }
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        SectionTitle {
            text: qsTr("At the start")
        }

        TextButton {
            objectName: "startButton"
            text: qsTr("Open the drawer")
            onClicked: startDrawer.open()
        }

        SectionTitle {
            text: qsTr("At the end")
        }

        TextButton {
            objectName: "endButton"
            text: qsTr("Open the end drawer")
            onClicked: endDrawer.open()
        }

        SectionTitle {
            text: qsTr("Not closed by a tap beside it")
        }

        TextButton {
            objectName: "stayingButton"
            text: qsTr("Open the drawer that stays")
            onClicked: stayingDrawer.show()
        }

        PageText {
            objectName: "choice"
            text: qsTr("Last choice: %1").arg(root.lastChoice)
        }
    }

    // Both are made with the page: a drag from the edge needs them
    Drawer {
        id: startDrawer

        objectName: "startDrawer"

        Rows {
            drawer: startDrawer
        }
    }

    Drawer {
        id: endDrawer

        objectName: "endDrawer"
        alignment: Drawer.End

        Rows {
            drawer: endDrawer
        }
    }

    OnDemand {
        id: stayingDrawer

        sourceComponent: Drawer {
            id: staying

            objectName: "stayingDrawer"
            drawerBarrierDismissible: false
            enableOpenDragGesture: false

            Rows {
                drawer: staying
            }
        }
    }
}
