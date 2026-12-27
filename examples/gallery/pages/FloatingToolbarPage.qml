// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// HorizontalFloatingToolbar and VerticalFloatingToolbar, the floating toolbars of Material 3
// Expressive, from Compose Material 3 (docs/decisions/0032, which takes from there what the
// original does not have, as docs/decisions/0025 takes a component from Material's Android
// library): a horizontal toolbar at the bottom of the page and a vertical one at its end,
// each with a leading and a trailing content that come and go with "Expanded", and below
// the horizontal one a toolbar beside a floating action button, which collapses into the
// button; a click on the button expands and collapses it, and so does the list in the middle
// of the page as it scrolls, by a FloatingToolbarVerticalNestedScroll. The colors are chosen
// above. The line at the top counts the clicks on their items. The original has
// no counterpart in the counter gallery.
Item {
    id: root

    property int clicks: 0

    component Action: IconButton {
        onClicked: ++root.clicks
    }

    ColumnLayout {
        id: controls

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        PageText {
            objectName: "state"
            text: qsTr("Clicks on items: %1").arg(root.clicks)
        }

        CheckBox {
            id: expanded

            objectName: "expanded"
            text: qsTr("Expanded")
            checked: true
        }

        SectionTitle {
            text: qsTr("Colors")
        }

        RowLayout {
            spacing: 8

            RadioButton {
                objectName: "standard"
                text: qsTr("Standard")
                checked: true
            }

            RadioButton {
                id: vibrant

                objectName: "vibrant"
                text: qsTr("Vibrant")
            }
        }
    }

    // A list that collapses the toolbar beside the button when it is scrolled up and expands
    // it when it is scrolled down again
    ListView {
        id: list

        objectName: "list"
        anchors.left: parent.left
        anchors.right: verticalToolbar.left
        anchors.top: controls.bottom
        anchors.bottom: horizontalToolbar.top
        anchors.margins: 16
        clip: true
        model: 40

        delegate: ListTile {
            required property int index

            width: ListView.view.width
            title: qsTr("Row %1").arg(index + 1)
        }

        FloatingToolbarVerticalNestedScroll {
            flickable: list
            expanded: buttonToolbar.expanded
            onExpand: buttonToolbar.expanded = true
            onCollapse: buttonToolbar.expanded = false
        }
    }

    HorizontalFloatingToolbar {
        id: horizontalToolbar

        objectName: "horizontal"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: buttonToolbar.top
        anchors.bottomMargin: 16
        expanded: expanded.checked
        colors: vibrant.checked ? HorizontalFloatingToolbar.Vibrant : HorizontalFloatingToolbar.Standard

        leadingContent: [
            Action {
                color: horizontalToolbar.toolbarContentColor
                icon.name: "arrow_back"
                text: qsTr("Back")
            }
        ]
        trailingContent: [
            Action {
                color: horizontalToolbar.toolbarContentColor
                icon.name: "more_vert"
                text: qsTr("More")
            }
        ]

        Action {
            color: horizontalToolbar.toolbarContentColor
            icon.name: "edit"
            text: qsTr("Edit")
        }

        Action {
            color: horizontalToolbar.toolbarContentColor
            icon.name: "favorite"
            text: qsTr("Favorite")
        }

        Action {
            color: horizontalToolbar.toolbarContentColor
            icon.name: "share"
            text: qsTr("Share")
        }
    }

    HorizontalFloatingToolbar {
        id: buttonToolbar

        objectName: "withButton"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        // FloatingToolbarDefaults.ScreenOffset (compose material3: FloatingToolbar.kt:689)
        anchors.bottomMargin: 16 + root.SafeArea.margins.bottom
        colors: vibrant.checked ? HorizontalFloatingToolbar.Vibrant : HorizontalFloatingToolbar.Standard

        floatingActionButton: FloatingToolbarFloatingActionButton {
            objectName: "fab"
            icon.name: "add"
            text: qsTr("Toggle toolbar")
            onClicked: buttonToolbar.expanded = !buttonToolbar.expanded
        }

        Action {
            color: buttonToolbar.toolbarContentColor
            icon.name: "edit"
            text: qsTr("Edit")
        }

        Action {
            color: buttonToolbar.toolbarContentColor
            icon.name: "favorite"
            text: qsTr("Favorite")
        }

        Action {
            color: buttonToolbar.toolbarContentColor
            icon.name: "share"
            text: qsTr("Share")
        }
    }

    VerticalFloatingToolbar {
        id: verticalToolbar

        objectName: "vertical"
        anchors.right: parent.right
        anchors.rightMargin: 16 + root.SafeArea.margins.right
        anchors.verticalCenter: parent.verticalCenter
        expanded: expanded.checked
        colors: vibrant.checked ? VerticalFloatingToolbar.Vibrant : VerticalFloatingToolbar.Standard

        leadingContent: [
            Action {
                color: verticalToolbar.toolbarContentColor
                icon.name: "arrow_upward"
                text: qsTr("Up")
            }
        ]
        trailingContent: [
            Action {
                color: verticalToolbar.toolbarContentColor
                icon.name: "arrow_downward"
                text: qsTr("Down")
            }
        ]

        Action {
            color: verticalToolbar.toolbarContentColor
            icon.name: "edit"
            text: qsTr("Edit")
        }

        Action {
            color: verticalToolbar.toolbarContentColor
            icon.name: "share"
            text: qsTr("Share")
        }
    }
}
