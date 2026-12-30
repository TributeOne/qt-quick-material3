// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// DropdownMenu: a choice, with what was chosen in the line below it; icons and a disabled entry; one
// that filters its entries by what is typed; one that is only chosen from; one that stays open; the
// filled field with an error; and one that is disabled.
Item {
    id: root

    readonly property var fruits: ["Apple", "Apricot", "Banana", "Blackberry", "Blueberry", "Cherry", "Fig", "Grape", "Kiwi", "Lemon", "Mango", "Orange", "Peach", "Pear", "Plum"]
    property string color: "blue"
    property list<DropdownMenuEntry> fruitEntries

    Component.onCompleted: root.fruitEntries = root.fruits.map(fruit => fruitComponent.createObject(root, {
            value: fruit,
            label: fruit
        }))

    Component {
        id: fruitComponent

        DropdownMenuEntry {}
    }

    component Sizes: DropdownMenu {
        DropdownMenuEntry {
            value: "small"
            label: qsTr("Small")
        }

        DropdownMenuEntry {
            value: "medium"
            label: qsTr("Medium")
        }

        DropdownMenuEntry {
            value: "large"
            label: qsTr("Large")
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
                Layout.topMargin: 0
                text: qsTr("A choice")
            }

            DropdownMenu {
                objectName: "colorDropdownMenu"
                labelText: qsTr("Color")
                initialSelection: "blue"
                onSelected: value => root.color = value ?? ""

                DropdownMenuEntry {
                    value: "blue"
                    label: qsTr("Blue")
                }

                DropdownMenuEntry {
                    value: "pink"
                    label: qsTr("Pink")
                }

                DropdownMenuEntry {
                    value: "green"
                    label: qsTr("Green")
                }
            }

            PageText {
                objectName: "selectedColor"
                text: qsTr("Selected: %1").arg(root.color)
            }

            SectionTitle {
                text: qsTr("With icons")
            }

            DropdownMenu {
                objectName: "iconDropdownMenu"
                labelText: qsTr("Action")
                leadingIcon: "search"

                DropdownMenuEntry {
                    value: "rename"
                    label: qsTr("Rename")
                    leadingIcon: "edit"
                }

                DropdownMenuEntry {
                    value: "duplicate"
                    label: qsTr("Duplicate")
                }

                DropdownMenuEntry {
                    value: "remove"
                    label: qsTr("Remove")
                    trailingIcon: "delete"
                    enabled: false
                }
            }

            SectionTitle {
                text: qsTr("Filtered by what is typed")
            }

            DropdownMenu {
                objectName: "filterDropdownMenu"
                Layout.fillWidth: true
                labelText: qsTr("Fruit")
                enableFilter: true
                requestFocusOnTap: true
                menuHeight: 250
                dropdownMenuEntries: root.fruitEntries
            }

            SectionTitle {
                text: qsTr("Only to choose from")
            }

            Sizes {
                objectName: "selectOnlyDropdownMenu"
                labelText: qsTr("Size")
                selectOnly: true
            }

            SectionTitle {
                text: qsTr("Stays open")
            }

            Sizes {
                objectName: "openDropdownMenu"
                labelText: qsTr("Size")
                closeBehavior: DropdownMenu.None
            }

            SectionTitle {
                text: qsTr("A filled field with an error")
            }

            Sizes {
                labelText: qsTr("Size")
                border: TextField.Underline
                filled: true
                errorText: qsTr("Choose one")
            }

            SectionTitle {
                text: qsTr("Disabled")
            }

            Sizes {
                labelText: qsTr("Size")
                enabled: false
                initialSelection: "medium"
            }
        }
    }
}
