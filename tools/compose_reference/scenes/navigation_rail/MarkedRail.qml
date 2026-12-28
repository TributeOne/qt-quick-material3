// SPDX-License-Identifier: BSD-3-Clause

// The series navigation_rail/*: the style's NavigationRail of three destinations with empty labels
// and without icons, as the original's side builds it. The choice goes
// between the first destination and the one in the middle with the trigger, and the indicator of
// the one in the middle has its marker color, set on the destination's indicatorItem as in
// navigation_bar/MarkedBar.qml, which also says why the rail has this color and no icons. Why the
// rail is 81 wide says NavigationRailScenes.kt.
//
// With the labels shown the middle of that indicator is at 8 + 64 + 16 from the top, which is
// where the original's is, at 4 + 56 + 4 + 24.
//
// Not compared by these scenes: the indicator's opacity, and the way of a label that is shown
// with the choice only.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the destination in the middle is the chosen one at the start
    property bool selected: false

    markers: ({
            indicator: "#FF00FF"
        })

    NavigationRail {
        width: 81
        height: scene.height
        backgroundColor: "#FF80FF"
        currentIndex: scene.selected !== scene.triggered ? 1 : 0
        labelType: NavigationRail.All
        primary: false

        NavigationRailDestination {}

        NavigationRailDestination {
            id: followed
        }

        NavigationRailDestination {}
    }

    Binding {
        property: "color"
        target: followed.indicatorItem
        value: scene.markers.indicator
        when: followed.indicatorItem !== null
    }
}
