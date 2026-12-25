// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// FilterChip: chips that filter a library, chips with an icon as avatar, chips without the
// check mark, disabled chips, a chip with a tooltip and chips that can be deleted. The chips
// of a section stand in a Wrap, 8 apart. Every chip takes taps the way an app does: it
// toggles itself. Below each section a line names its selected chips. A chip that is deleted
// goes, and the button below its section brings the deleted ones back.
Item {
    id: root

    // The chips of a section: one for each label, with the icon of the same place as its
    // avatar where there are icons
    component Chips: Wrap {
        id: chips

        property list<string> labels
        property list<string> icons
        property list<string> selected
        property bool showCheckmark: true
        property string tooltip
        property bool deletable: false

        // Brings the deleted chips back
        function restore() {
            for (let i = 0; i < chips.children.length; ++i) {
                const chip = chips.children[i] as FilterChip;
                if (chip !== null)
                    chip.visible = true;
            }
        }

        Layout.fillWidth: true
        spacing: 8
        runSpacing: 8

        Repeater {
            model: chips.labels

            FilterChip {
                id: chip

                required property string modelData
                required property int index
                // the name of the chip's icon; empty: a chip without an avatar
                readonly property string iconName: chip.index < chips.icons.length ? chips.icons[chip.index] : ""

                objectName: chip.modelData
                text: chip.modelData
                checked: chips.selected.indexOf(chip.modelData) >= 0
                showCheckmark: chips.showCheckmark
                tooltip: chips.tooltip
                deletable: chips.deletable
                avatar: chip.iconName !== "" ? avatarIcon : null
                // what a deletion does is the app's: here the chip goes, and is no longer
                // selected
                onDeleted: {
                    chip.checked = false;
                    chip.visible = false;
                }

                Icon {
                    id: avatarIcon

                    name: chip.iconName
                    visible: chip.avatar === avatarIcon
                }
            }
        }
    }

    // The line below a section: the labels of its selected chips, in their order
    component SelectionText: Label {
        required property Chips chips

        text: qsTr("Selected: %1").arg(root.selectionOf(chips))
    }

    function selectionOf(chips: Chips): string {
        const labels = [];
        for (let i = 0; i < chips.children.length; ++i) {
            const chip = chips.children[i] as FilterChip;
            if (chip !== null && chip.checked)
                labels.push(chip.text);
        }
        return labels.length > 0 ? labels.join(", ") : qsTr("none");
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
                text: qsTr("Filter chips")
            }

            Chips {
                id: library

                objectName: "library"
                labels: [qsTr("Albums"), qsTr("Artists"), qsTr("Songs"), qsTr("Playlists"), qsTr("On this device")]
                selected: [qsTr("Albums")]
            }

            SelectionText {
                chips: library
            }

            SectionTitle {
                text: qsTr("With avatars")
            }

            Chips {
                id: avatars

                objectName: "avatars"
                labels: [qsTr("Albums"), qsTr("Artists"), qsTr("Songs")]
                icons: ["album", "person", "music_note"]
                selected: [qsTr("Artists")]
            }

            SelectionText {
                chips: avatars
            }

            SectionTitle {
                text: qsTr("Without the check mark")
            }

            Chips {
                id: withoutCheckmark

                objectName: "withoutCheckmark"
                labels: [qsTr("Day"), qsTr("Week"), qsTr("Month")]
                selected: [qsTr("Week")]
                showCheckmark: false
            }

            SelectionText {
                chips: withoutCheckmark
            }

            SectionTitle {
                text: qsTr("Disabled")
            }

            Chips {
                id: disabledChips

                objectName: "disabledChips"
                enabled: false
                labels: [qsTr("Albums"), qsTr("Artists"), qsTr("Songs")]
                icons: ["", "", "music_note"]
                selected: [qsTr("Artists"), qsTr("Songs")]
            }

            SelectionText {
                chips: disabledChips
            }

            SectionTitle {
                text: qsTr("With a tooltip")
            }

            Chips {
                id: withTooltip

                objectName: "withTooltip"
                labels: [qsTr("On this device")]
                tooltip: qsTr("Only what is on this device")
            }

            SelectionText {
                chips: withTooltip
            }

            SectionTitle {
                text: qsTr("That can be deleted")
            }

            Chips {
                id: deletableChips

                objectName: "deletableChips"
                labels: [qsTr("Jazz"), qsTr("Rock"), qsTr("Classical")]
                selected: [qsTr("Rock")]
                deletable: true
            }

            SelectionText {
                chips: deletableChips
            }

            TextButton {
                text: qsTr("Bring back")
                onClicked: deletableChips.restore()
            }
        }
    }
}
