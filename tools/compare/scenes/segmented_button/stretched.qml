// SPDX-License-Identifier: BSD-3-Clause

// A segmented button with three labels, the first one selected, 320 wide in
// the middle of the scene: the width is split into three equal segments. The
// part container is the button's outline (its background), segment_0 to
// segment_2 are the segments' buttons, label_0 to label_2 the lines of their
// labels, check the square of the selected segment's check and tap_target the
// button itself.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(button.background),
            segment_0: surface(button.itemAt(0)),
            segment_1: surface(button.itemAt(1)),
            segment_2: surface(button.itemAt(2)),
            label_0: text((button.itemAt(0) as SegmentedButtonSegment).labelItem),
            label_1: text((button.itemAt(1) as SegmentedButtonSegment).labelItem),
            label_2: text((button.itemAt(2) as SegmentedButtonSegment).labelItem),
            check: icon((button.itemAt(0) as SegmentedButtonSegment).iconItem),
            tap_target: surface(button)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    SegmentedButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 320
        selected: [0]

        ButtonSegment {
            label: "All"
        }

        ButtonSegment {
            label: "Bookmarked"
        }

        ButtonSegment {
            label: "On this device"
        }
    }
}
