// SPDX-License-Identifier: BSD-3-Clause

// A segmented button with three labels, the second one selected, centered:
// enabled, hovered, focused, pressed and disabled, all on the first segment,
// which is not selected. The part container is the button's outline (its
// background), segment_0 to segment_2 are the segments' buttons, label_0 to
// label_2 the lines of their labels, check the square of the selected
// segment's check and tap_target the button itself.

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
            check: icon((button.itemAt(1) as SegmentedButtonSegment).iconItem),
            tap_target: surface(button)
        })
    target: button.itemAt(0)

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    SegmentedButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        selected: [1]

        ButtonSegment {
            label: "Day"
        }

        ButtonSegment {
            label: "Week"
        }

        ButtonSegment {
            label: "Month"
        }
    }
}
