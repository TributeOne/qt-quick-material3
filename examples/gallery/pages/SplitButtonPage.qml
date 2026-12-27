// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SplitButton, the split button of Material 3 Expressive, from Compose Material 3
// (docs/decisions/0032, which takes from there what the original does not have, as
// docs/decisions/0025 takes a component from Material's Android library): its four kinds,
// filled, tonal, elevated and outlined, each with a trailing button that a click checks; a
// disabled one; and the five sizes. The line at the top counts the clicks on the leading
// buttons and those on the trailing ones. The original has no counterpart in the counter
// gallery.
Item {
    id: root

    property int clicks: 0
    property int trailingClicks: 0

    component Split: SplitButton {
        text: qsTr("Send")
        iconName: "send"
        trailingIconName: "keyboard_arrow_down"
        trailingText: qsTr("More ways to send")
        checkable: true
        onClicked: ++root.clicks
        onTrailingClicked: ++root.trailingClicks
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
                objectName: "clicks"
                text: qsTr("Clicks: %1, on the trailing button: %2").arg(root.clicks).arg(root.trailingClicks)
            }

            SectionTitle {
                text: qsTr("Filled")
            }

            Split {
                objectName: "filled"
            }

            SectionTitle {
                text: qsTr("Tonal")
            }

            Split {
                objectName: "tonal"
                variant: SplitButton.Tonal
            }

            SectionTitle {
                text: qsTr("Elevated")
            }

            Split {
                objectName: "elevated"
                variant: SplitButton.Elevated
            }

            SectionTitle {
                text: qsTr("Outlined")
            }

            Split {
                objectName: "outlined"
                variant: SplitButton.Outlined
            }

            SectionTitle {
                text: qsTr("Disabled")
            }

            Split {
                objectName: "disabled"
                enabled: false
            }

            SectionTitle {
                text: qsTr("Sizes")
            }

            Split {
                objectName: "xsmall"
                sizeVariant: ButtonSizeVariant.XSmall
            }

            Split {
                objectName: "medium"
                variant: SplitButton.Tonal
                sizeVariant: ButtonSizeVariant.Medium
            }

            Split {
                objectName: "large"
                variant: SplitButton.Outlined
                sizeVariant: ButtonSizeVariant.Large
            }

            Split {
                objectName: "xlarge"
                variant: SplitButton.Elevated
                sizeVariant: ButtonSizeVariant.XLarge
            }
        }
    }
}
