// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// SegmentedButton: three segments at their own width, two buttons as wide as the page,
// a disabled button, a disabled segment, a multiple selection that may be empty, segments
// with icons, segments with icons only and a button without the check. Every button takes
// taps the way an app does: selectionChanged writes selected. Below each a line names the
// selection.
Item {
    id: root

    // The line below a button: the labels of its selected segments, in their order, or the
    // tooltips of those without a label
    component SelectionText: Label {
        required property SegmentedButton button

        text: qsTr("Selected: %1").arg(root.selectionOf(button))
    }

    function selectionOf(button: SegmentedButton): string {
        const labels = [];
        for (let i = 0; i < button.segments.length; ++i) {
            if (button.selected.indexOf(i) < 0)
                continue;
            const segment = button.segments[i];
            labels.push(segment.label !== "" ? segment.label : segment.tooltip);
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
                text: qsTr("Three segments")
            }

            SegmentedButton {
                id: threeSegments

                objectName: "threeSegments"
                selected: [1]
                onSelectionChanged: selection => threeSegments.selected = selection

                ButtonSegment {
                    label: qsTr("Day")
                }

                ButtonSegment {
                    label: qsTr("Week")
                }

                ButtonSegment {
                    label: qsTr("Month")
                }
            }

            SelectionText {
                button: threeSegments
            }

            SectionTitle {
                text: qsTr("Full width")
            }

            SegmentedButton {
                id: fullWidth

                objectName: "fullWidth"
                Layout.fillWidth: true
                selected: [0]
                onSelectionChanged: selection => fullWidth.selected = selection

                ButtonSegment {
                    label: qsTr("No code")
                }

                ButtonSegment {
                    label: qsTr("Owner code")
                }

                ButtonSegment {
                    label: qsTr("Invitation code")
                }
            }

            SelectionText {
                button: fullWidth
            }

            SectionTitle {
                text: qsTr("Filter")
            }

            SegmentedButton {
                id: filter

                objectName: "filter"
                Layout.fillWidth: true
                selected: [0]
                onSelectionChanged: selection => filter.selected = selection

                ButtonSegment {
                    label: qsTr("All")
                }

                ButtonSegment {
                    label: qsTr("Bookmarked")
                }

                ButtonSegment {
                    label: qsTr("On this device")
                }
            }

            SelectionText {
                button: filter
            }

            SectionTitle {
                text: qsTr("Disabled")
            }

            SegmentedButton {
                id: disabledButton

                objectName: "disabledButton"
                enabled: false
                selected: [1]
                onSelectionChanged: selection => disabledButton.selected = selection

                ButtonSegment {
                    label: qsTr("1 day")
                }

                ButtonSegment {
                    label: qsTr("7 days")
                }

                ButtonSegment {
                    label: qsTr("30 days")
                }
            }

            SelectionText {
                button: disabledButton
            }

            SectionTitle {
                text: qsTr("Disabled segment")
            }

            SegmentedButton {
                id: disabledSegment

                objectName: "disabledSegment"
                selected: [0]
                onSelectionChanged: selection => disabledSegment.selected = selection

                ButtonSegment {
                    label: qsTr("Day")
                }

                ButtonSegment {
                    label: qsTr("Week")
                }

                ButtonSegment {
                    label: qsTr("Month")
                    enabled: false
                }
            }

            SelectionText {
                button: disabledSegment
            }

            SectionTitle {
                text: qsTr("Multiple selection")
            }

            SegmentedButton {
                id: multiple

                objectName: "multiple"
                multiSelectionEnabled: true
                emptySelectionAllowed: true
                selected: [1, 2]
                onSelectionChanged: selection => multiple.selected = selection

                ButtonSegment {
                    label: qsTr("S")
                }

                ButtonSegment {
                    label: qsTr("M")
                }

                ButtonSegment {
                    label: qsTr("L")
                }

                ButtonSegment {
                    label: qsTr("XL")
                }
            }

            SelectionText {
                button: multiple
            }

            SectionTitle {
                text: qsTr("With icons")
            }

            SegmentedButton {
                id: withIcons

                objectName: "withIcons"
                selected: [1]
                onSelectionChanged: selection => withIcons.selected = selection

                ButtonSegment {
                    label: qsTr("Day")
                    iconName: "calendar_view_day"
                }

                ButtonSegment {
                    label: qsTr("Week")
                    iconName: "calendar_view_week"
                }

                ButtonSegment {
                    label: qsTr("Month")
                    iconName: "calendar_view_month"
                }
            }

            SelectionText {
                button: withIcons
            }

            SectionTitle {
                text: qsTr("Icons only")
            }

            SegmentedButton {
                id: iconsOnly

                objectName: "iconsOnly"
                selected: [1]
                onSelectionChanged: selection => iconsOnly.selected = selection

                ButtonSegment {
                    iconName: "calendar_view_day"
                    tooltip: qsTr("Day")
                }

                ButtonSegment {
                    iconName: "calendar_view_week"
                    tooltip: qsTr("Week")
                }

                ButtonSegment {
                    iconName: "calendar_view_month"
                    tooltip: qsTr("Month")
                }
            }

            SelectionText {
                button: iconsOnly
            }

            SectionTitle {
                text: qsTr("No check")
            }

            SegmentedButton {
                id: noCheck

                objectName: "noCheck"
                showSelectedIcon: false
                selected: [1]
                onSelectionChanged: selection => noCheck.selected = selection

                ButtonSegment {
                    label: qsTr("Day")
                }

                ButtonSegment {
                    label: qsTr("Week")
                }

                ButtonSegment {
                    label: qsTr("Month")
                }
            }

            SelectionText {
                button: noCheck
            }
        }
    }
}
