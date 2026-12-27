// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// FloatingActionButtonMenu, the FAB menu of Material 3 Expressive, from Compose Material 3
// (docs/decisions/0032, which takes from there what the original does not have, as
// docs/decisions/0025 takes a component from Material's Android library): a
// ToggleFloatingActionButton at the bottom of the page that opens into three items above it,
// which come one after the other. The size of the button and the side of the menu are chosen
// above. The menu does not close by itself: here an item, a press beside the menu and Escape
// close it, each by the page. The line at the top says whether it is expanded and counts the
// clicks on its items. The original has no counterpart in the counter gallery.
Item {
    id: root

    property int clicks: 0

    component Entry: FloatingActionButtonMenuItem {
        onClicked: {
            ++root.clicks;
            fab.checked = false;
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        PageText {
            objectName: "state"
            text: qsTr("Expanded: %1, clicks on items: %2").arg(menu.expanded ? qsTr("yes") : qsTr("no")).arg(root.clicks)
        }

        SectionTitle {
            text: qsTr("Size of the button")
        }

        RowLayout {
            spacing: 8

            RadioButton {
                id: baseline

                objectName: "baseline"
                text: qsTr("56")
                checked: true
            }

            RadioButton {
                id: medium

                objectName: "medium"
                text: qsTr("80")
            }

            RadioButton {
                objectName: "large"
                text: qsTr("96")
            }
        }

        SectionTitle {
            text: qsTr("Side of the menu")
        }

        RowLayout {
            spacing: 8

            RadioButton {
                id: atEnd

                objectName: "end"
                text: qsTr("End")
                checked: true
            }

            RadioButton {
                id: atStart

                objectName: "start"
                text: qsTr("Start")
            }

            RadioButton {
                objectName: "center"
                text: qsTr("Center")
            }
        }
    }

    // A press beside the expanded menu closes it: the page's, the menu has no scrim
    MouseArea {
        anchors.fill: parent
        enabled: menu.expanded
        onPressed: fab.checked = false
    }

    FloatingActionButtonMenu {
        id: menu

        objectName: "menu"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.SafeArea.margins.bottom
        expanded: fab.checked
        horizontalAlignment: atEnd.checked ? Qt.AlignRight : atStart.checked ? Qt.AlignLeft : Qt.AlignHCenter
        Keys.onEscapePressed: fab.checked = false

        button: ToggleFloatingActionButton {
            id: fab

            objectName: "fab"
            sizeVariant: baseline.checked ? ToggleFloatingActionButton.Baseline : medium.checked ? ToggleFloatingActionButton.Medium : ToggleFloatingActionButton.Large
            icon.name: "add"
            checkedIconName: "close"
            text: qsTr("Toggle menu")
        }

        Entry {
            objectName: "reply"
            text: qsTr("Reply")
            icon.name: "reply"
        }

        Entry {
            objectName: "forward"
            text: qsTr("Forward")
            icon.name: "forward"
        }

        Entry {
            objectName: "archive"
            text: qsTr("Archive")
            icon.name: "archive"
        }
    }
}
