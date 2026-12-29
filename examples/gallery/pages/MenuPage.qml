// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Menu: PopupMenuButton at the start and at the end of a row (the menu grows from the
// nearer edge), over and under its button, a menu with a separator and a disabled entry,
// a menu that scrolls, and a menu opened by a text button. Below them, always with
// Theme.Material3Expressive, what the original's menu does not have: groups with titles, icons
// and second lines, entries that are selected or not, one of several, and the vibrant colors.
Item {
    id: root

    property string chosen: qsTr("nothing yet")

    // The text above a part that the original's page does not have
    component ExpressiveText: PageText {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
    }

    // Groups, icons and selection, in the colors of the menu
    component GroupedMenu: Menu {
        id: grouped

        MenuGroup {
            title: qsTr("Edit")

            MenuItem {
                text: qsTr("Rename")
                icon.name: "edit"
                trailingText: qsTr("F2")
                onTriggered: root.chosen = text
            }

            MenuItem {
                text: qsTr("Duplicate")
                supportingText: qsTr("In the same folder")
                icon.name: "content_copy"
                onTriggered: root.chosen = text
            }

            MenuSeparator {}

            MenuItem {
                text: qsTr("Delete")
                icon.name: "delete"
                enabled: false
            }
        }

        MenuGroup {
            title: qsTr("Show")

            MenuItem {
                text: qsTr("Hidden files")
                checkable: true
                checked: true
            }

            MenuItem {
                text: qsTr("Favorites")
                icon.name: "favorite_border"
                selectedIcon: "favorite"
                checkable: true
            }
        }

        MenuGroup {
            MenuItem {
                text: qsTr("Settings")
                icon.name: "settings"
                trailingIcon: "chevron_right"
                onTriggered: root.chosen = text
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

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("chosen: %1").arg(root.chosen)
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("PopupMenuButton, over the button, at the start and at the end")
            }

            RowLayout {
                Layout.fillWidth: true

                PopupMenuButton {
                    objectName: "startMenuButton"
                    Accessible.name: qsTr("More")

                    MenuItem {
                        text: qsTr("Rename")
                        onTriggered: root.chosen = text
                    }

                    MenuItem {
                        text: qsTr("Duplicate")
                        onTriggered: root.chosen = text
                    }

                    MenuSeparator {}

                    MenuItem {
                        text: qsTr("Delete")
                        enabled: false
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                PopupMenuButton {
                    objectName: "endMenuButton"
                    Accessible.name: qsTr("More")

                    MenuItem {
                        text: qsTr("Share")
                        onTriggered: root.chosen = text
                    }

                    MenuItem {
                        text: qsTr("An entry with a longer text")
                        onTriggered: root.chosen = text
                    }
                }
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("PopupMenuButton, under the button")
            }

            PopupMenuButton {
                objectName: "underMenuButton"
                Accessible.name: qsTr("More")
                position: PopupMenuButton.Under
                onMenuCanceled: root.chosen = qsTr("canceled")

                MenuItem {
                    text: qsTr("First")
                    onTriggered: root.chosen = text
                }

                MenuItem {
                    text: qsTr("Second")
                    onTriggered: root.chosen = text
                }
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("a menu that scrolls, opened by a text button")
            }

            TextButton {
                id: scrollingOpener

                objectName: "scrollingMenuOpener"
                text: qsTr("Open")
                onClicked: scrolling.popup(scrollingOpener, 0, scrollingOpener.height)

                Menu {
                    id: scrolling

                    objectName: "scrollingMenu"

                    Repeater {
                        model: 30

                        MenuItem {
                            required property int index

                            text: qsTr("Entry %1").arg(index + 1)
                            onTriggered: root.chosen = text
                        }
                    }
                }
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("a separator in a layout")
            }

            MenuSeparator {
                Layout.fillWidth: true
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("MenuAnchor: icons, a shortcut, checked entries and submenus")
            }

            MenuAnchor {
                id: anchor

                objectName: "menuAnchor"

                menu: Menu {
                    MenuItem {
                        text: qsTr("Rename")
                        icon.name: "edit"
                        trailingText: qsTr("F2")
                        onTriggered: root.chosen = text
                    }

                    MenuItem {
                        text: qsTr("Hidden files")
                        checkable: true
                        checked: true
                    }

                    MenuItem {
                        text: qsTr("By name")
                        checkable: true
                        checked: true
                        ButtonGroup.group: anchorOrder
                    }

                    MenuItem {
                        text: qsTr("By date")
                        checkable: true
                        ButtonGroup.group: anchorOrder
                    }

                    Menu {
                        title: qsTr("Move to")

                        MenuItem {
                            text: qsTr("Archive")
                            onTriggered: root.chosen = text
                        }

                        Menu {
                            title: qsTr("Folder")

                            MenuItem {
                                text: qsTr("Pictures")
                                onTriggered: root.chosen = text
                            }
                        }
                    }

                    MenuItem {
                        text: qsTr("Delete")
                        enabled: false
                    }
                }

                FilledButton {
                    objectName: "menuAnchorOpener"
                    text: qsTr("Open the menu")
                    onClicked: anchor.toggle()
                }
            }

            ButtonGroup {
                id: anchorOrder
            }

            PageText {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("MenuBar")
            }

            MenuBar {
                objectName: "menuBar"

                Menu {
                    title: qsTr("&File")

                    MenuItem {
                        text: qsTr("New")
                        onTriggered: root.chosen = text
                    }

                    MenuItem {
                        text: qsTr("Close")
                        onTriggered: root.chosen = text
                    }
                }

                Menu {
                    title: qsTr("&View")

                    Menu {
                        title: qsTr("Zoom")

                        MenuItem {
                            text: qsTr("In")
                            onTriggered: root.chosen = text
                        }

                        MenuItem {
                            text: qsTr("Out")
                            onTriggered: root.chosen = text
                        }
                    }
                }
            }

            ExpressiveText {
                text: qsTr("Material 3 Expressive: groups, icons and selection")
            }

            PopupMenuButton {
                objectName: "groupedMenuButton"
                Accessible.name: qsTr("More")
                Theme.styleVariant: Theme.Material3Expressive
                position: PopupMenuButton.Under
                menuComponent: GroupedMenu {}
            }

            ExpressiveText {
                text: qsTr("Material 3 Expressive: the vibrant colors")
            }

            PopupMenuButton {
                objectName: "vibrantMenuButton"
                Accessible.name: qsTr("More")
                Theme.styleVariant: Theme.Material3Expressive
                position: PopupMenuButton.Under
                menuComponent: GroupedMenu {
                    colors: Menu.Vibrant
                }
            }

            ExpressiveText {
                text: qsTr("Material 3 Expressive: one of several")
            }

            PopupMenuButton {
                objectName: "exclusiveMenuButton"
                Accessible.name: qsTr("More")
                Theme.styleVariant: Theme.Material3Expressive
                position: PopupMenuButton.Under

                MenuItem {
                    text: qsTr("By name")
                    checkable: true
                    checked: true
                    ButtonGroup.group: order
                }

                MenuItem {
                    text: qsTr("By date")
                    checkable: true
                    ButtonGroup.group: order
                }

                MenuItem {
                    text: qsTr("By size")
                    checkable: true
                    ButtonGroup.group: order
                }
            }

            ButtonGroup {
                id: order
            }
        }
    }
}
