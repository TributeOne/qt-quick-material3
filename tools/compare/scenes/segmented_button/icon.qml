// SPDX-License-Identifier: BSD-3-Clause

// A segmented button with an icon before each label, the second one selected,
// centered: enabled and disabled. The selected segment shows the check in
// place of its icon. The part container is the button's outline (its
// background), segment_0 to segment_2 are the segments' buttons, label_0 to
// label_2 the lines of their labels, icon_0 to icon_2 the squares of their
// icons (icon_1 the check) and tap_target the button itself.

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
            icon_0: icon((button.itemAt(0) as SegmentedButtonSegment).iconItem),
            icon_1: icon((button.itemAt(1) as SegmentedButtonSegment).iconItem),
            icon_2: icon((button.itemAt(2) as SegmentedButtonSegment).iconItem),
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
        enabled: scene.sceneState !== "disabled"
        selected: [1]

        ButtonSegment {
            label: "Day"
            iconName: "calendar_view_day"
        }

        ButtonSegment {
            label: "Week"
            iconName: "calendar_view_week"
        }

        ButtonSegment {
            label: "Month"
            iconName: "calendar_view_month"
        }
    }
}
