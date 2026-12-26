// SPDX-License-Identifier: BSD-3-Clause

// The series navigation_bar/*: the style's NavigationBar of three destinations without
// labels and without icons, as wide as the scene, as the original's side builds it. The
// choice goes between the first destination and the one in the middle with the trigger, and
// the indicator of the one in the middle has its marker color; the indicators of the others
// keep the style's. The marker is set on the destination's indicatorItem, which the style
// has for measuring and which is null while the indicator is not drawn: the bar's
// indicatorColor is one color for all its destinations.
//
// The bar's color is the one of the original's side too. The indicator fades while it
// changes its width, and over this color, just farther than a half from the marker, it is
// found from an opacity of 1/128 on (m3series/measure.py, steps 1 and 3), where over the
// bar's own color it would be found from half its opacity on. An icon on the indicator
// would be taken for the background of the measuring, hence none.
//
// Not compared by these scenes: the indicator's opacity. What is followed is where the
// indicator is and how large; the bar is painted #FF80FF only so that the fading indicator
// can be measured from a low opacity on. Not covered either: the label behavior
// OnlyShowSelected, where the icon and the label move by the fast spatial spring; these
// destinations have no labels.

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

    NavigationBar {
        anchors.fill: parent
        backgroundColor: "#FF80FF"
        currentIndex: scene.selected !== scene.triggered ? 1 : 0
        labelBehavior: NavigationBar.AlwaysHide
        primary: false

        NavigationDestination {}

        NavigationDestination {
            id: followed
        }

        NavigationDestination {}
    }

    Binding {
        property: "color"
        target: followed.indicatorItem
        value: scene.markers.indicator
        when: followed.indicatorItem !== null
    }
}
