// SPDX-License-Identifier: BSD-3-Clause

// The series button_group/overflow: the style's MaterialButtonGroup of three FilledButtons,
// each 80 wide and without a label, in a width of 132, in the middle of a white box. One
// button fits beside the indicator of what does not fit; nothing moves. What is followed is
// where the first button and the indicator are: their containers have their marker colors,
// and the indicator's icon has its container's.
//
// The group needs 140, the indicator's 48, the button's 80 and the space of 12 after the
// button, 8 more than it has (ButtonGroupScenes.kt). The style's group leaves the row where
// it is and lets the indicator stand out at its end; the original moves the whole row by
// half of what stands out (the style's docs/components.md, "Button group", "Otherwise than
// in Compose").
//
// Not covered: the menu of the indicator and its entries, a group of which no button fits,
// a mirrored layout, and children with a weight.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property IconButton indicator: group.overflowItem as IconButton

    markers: ({
            first: "#FF00FF",
            indicator: "#00FFFF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    MaterialButtonGroup {
        id: group

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 132

        FilledButton {
            backgroundColor: scene.markers.first
            implicitWidth: 80
        }

        FilledButton {
            implicitWidth: 80
        }

        FilledButton {
            implicitWidth: 80
        }
    }

    Binding {
        property: "color"
        target: scene.indicator
        value: scene.markers.indicator
        when: scene.indicator !== null
    }

    Binding {
        property: "color"
        target: scene.indicator === null ? null : scene.indicator.background
        value: scene.markers.indicator
        when: scene.indicator !== null
    }
}
