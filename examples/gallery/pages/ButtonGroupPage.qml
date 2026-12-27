// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// MaterialButtonGroup, the button group of Material 3 Expressive, from Compose Material 3
// (docs/decisions/0032, which takes from there what the original does not have, as
// docs/decisions/0025 takes a component from Material's Android library): a standard group,
// whose pressed button grows while its neighbors give way; a group with icon buttons; a
// group as wide as the page whose first button has a weight; a connected group of which one
// button is checked, and one of which several may be; and a group with more buttons than a
// narrow page has room for, whose rest is in the menu of the indicator at its end. The line
// at the top counts the clicks. The original has no counterpart in the counter gallery.
//
// The switches at the top give the buttons their Material 3 Expressive form
// (Theme.styleVariant on the page's content), in which a checkable button has the colors of a
// toggle button, and the standard motion scheme in the place of the expressive one
// (Theme.motionScheme), by whose fast spatial spring the widths and the shapes move in both
// levels.
Item {
    id: root

    property int clicks: 0
    property bool expressive: true
    property bool standardMotion: false

    // The style's Switch draws no label (the source's has none): the text beside it
    component SwitchRow: RowLayout {
        id: switchRow

        property alias text: toggle.text
        property alias checked: toggle.checked

        signal toggled

        Layout.fillWidth: true
        spacing: 16

        Switch {
            id: toggle

            objectName: switchRow.objectName + "Switch"
            onToggled: switchRow.toggled()
        }

        PageText {
            Layout.fillWidth: true
            text: toggle.text
            wrapMode: Text.Wrap
            // the switch has the text as its name
            Accessible.ignored: true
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
            Theme.styleVariant: root.expressive ? Theme.Material3Expressive : Theme.Material3
            Theme.motionScheme: root.standardMotion ? Theme.StandardMotion : Theme.ExpressiveMotion

            SwitchRow {
                id: expressiveRow

                objectName: "expressive"
                text: qsTr("Material 3 Expressive")
                checked: root.expressive
                onToggled: root.expressive = expressiveRow.checked
            }

            SwitchRow {
                id: motionRow

                objectName: "standardMotion"
                text: qsTr("Standard motion scheme")
                checked: root.standardMotion
                onToggled: root.standardMotion = motionRow.checked
            }

            PageText {
                objectName: "clicks"
                text: qsTr("Clicks: %1").arg(root.clicks)
            }

            SectionTitle {
                text: qsTr("Standard")
            }

            MaterialButtonGroup {
                objectName: "standard"

                FilledButton {
                    text: qsTr("Reply")
                    onClicked: ++root.clicks
                }

                FilledButton {
                    text: qsTr("Forward")
                    tonal: true
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    text: qsTr("Archive")
                    onClicked: ++root.clicks
                }
            }

            SectionTitle {
                text: qsTr("Icon buttons")
            }

            MaterialButtonGroup {
                objectName: "icons"

                IconButton {
                    variant: IconButton.Filled
                    icon.name: "add"
                    tooltip: qsTr("Add")
                    onClicked: ++root.clicks
                }

                IconButton {
                    variant: IconButton.FilledTonal
                    icon.name: "search"
                    tooltip: qsTr("Search")
                    onClicked: ++root.clicks
                }

                IconButton {
                    variant: IconButton.Outlined
                    icon.name: "bookmark_border"
                    tooltip: qsTr("Bookmark")
                    onClicked: ++root.clicks
                }

                FilledButton {
                    text: qsTr("Share")
                    icon.name: "share"
                    onClicked: ++root.clicks
                }
            }

            SectionTitle {
                text: qsTr("Full width, the first button with a weight")
            }

            MaterialButtonGroup {
                objectName: "weighted"
                Layout.fillWidth: true

                FilledButton {
                    text: qsTr("Save")
                    ButtonGroupItem.weight: 1
                    onClicked: ++root.clicks
                }

                FilledButton {
                    text: qsTr("Discard")
                    tonal: true
                    onClicked: ++root.clicks
                }
            }

            SectionTitle {
                text: qsTr("Connected, one selected")
            }

            MaterialButtonGroup {
                objectName: "single"
                connected: true

                FilledButton {
                    text: qsTr("Day")
                    checkable: true
                    checked: true
                    autoExclusive: true
                    onClicked: ++root.clicks
                }

                FilledButton {
                    text: qsTr("Week")
                    checkable: true
                    autoExclusive: true
                    onClicked: ++root.clicks
                }

                FilledButton {
                    text: qsTr("Month")
                    checkable: true
                    autoExclusive: true
                    onClicked: ++root.clicks
                }
            }

            SectionTitle {
                text: qsTr("Connected, several selected")
            }

            MaterialButtonGroup {
                objectName: "multiple"
                connected: true

                OutlinedButton {
                    text: qsTr("Bold")
                    checkable: true
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    text: qsTr("Italic")
                    checkable: true
                    checked: true
                    onClicked: ++root.clicks
                }

                OutlinedButton {
                    text: qsTr("Underlined")
                    checkable: true
                    onClicked: ++root.clicks
                }
            }

            SectionTitle {
                text: qsTr("More buttons than fit")
            }

            MaterialButtonGroup {
                objectName: "overflow"
                Layout.fillWidth: true

                Repeater {
                    model: [qsTr("Reply"), qsTr("Reply all"), qsTr("Forward"), qsTr("Archive"), qsTr("Mark as unread"), qsTr("Move to folder"), qsTr("Delete")]

                    FilledButton {
                        required property string modelData

                        text: modelData
                        tonal: true
                        onClicked: ++root.clicks
                    }
                }
            }
        }
    }
}
