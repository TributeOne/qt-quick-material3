// SPDX-License-Identifier: BSD-3-Clause

// The series snack_bar/*: the style's SnackBar without a text at the bottom of the scene,
// fixed, the default, shown or hidden with the trigger. It stays until it is hidden
// (persist), so that no time of its own ends the scene. The container has its marker
// color, the bar's backgroundColor, as the original's side gives one to its Snackbar.
//
// The page below the bar has the color of the original's side: the original's bar fades
// while it changes its size, and over this color, just farther than a half from the
// marker, it is found from an opacity of 1/128 on (m3series/measure.py, steps 1 and 3;
// navigation_bar/MarkedBar.qml). The style's fixed bar does not fade. Its shadow is not
// shown (elevation 0): a shadow darkens the page around the bar, and what is darker than
// the page is closer to the marker.
//
// Not compared by these scenes: the opacity of the bar. What is followed is where the
// container is and how large; the page is painted #FF80FF only so that a fading bar can be
// measured from a low opacity on. Not covered either: a floating bar, which is uncovered
// and fades, the text, an action and a close icon, the time a bar stays, and a bar that is
// shown again while it leaves.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the bar is shown at the start
    property bool shown: false

    markers: ({
            bar: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#FF80FF"
    }

    SnackBar {
        backgroundColor: scene.markers.bar
        elevation: 0
        persist: true
        visible: scene.shown !== scene.triggered
    }
}
