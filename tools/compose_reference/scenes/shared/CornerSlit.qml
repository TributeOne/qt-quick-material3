// SPDX-License-Identifier: BSD-3-Clause

// Shows a corner radius as a height, as CornerSlit.kt of the original's side does. The
// measuring knows only the box of a marker color (m3series/measure.py), and the box of a
// container says nothing of its corners. So the container is painted in the marker color and
// this covers it with white but for a vertical slit of `slit` at one of its ends, over its
// full height. What is left of the marker is the container between its two corners at that
// end, and its box is as high as the highest column of the slit, the one farthest from the
// end, at the distance d of the slit's width:
//
//   inset(r) = r - sqrt(2 * r * d - d * d)      for a radius r of at least d, else 0
//   height   = h - inset(top) - inset(bottom)
//   y        = the container's center + (inset(top) - inset(bottom)) / 2
//
// The slit is three device pixels wide at the pixel ratio 3, and its last column lies from
// d = 2/3 to d = 1: what the measuring finds is the height at about that column's middle,
// d = 5/6. For a container 40 high whose two corners have the same radius that is 36.89 for a
// radius of 4, 31.11 for 8 and 11.43 for 20, which is the full corner. Near its end the arc
// is steep, and the two sides' renderers do not draw it alike. The original's heights stay
// within -0.21 and +0.06 of these; this side's are lower by an amount that depends on the
// radius and has a step in it, up to 0.51, since the container is a Rectangle of Qt Quick,
// whose arc is drawn in segments with a smoothed edge. The two sides' heights for one radius
// differ by up to 0.38 logical pixels, 1.14 device pixels, and a radius that is wrong by less
// than about 0.25 is not seen through the slit (README.md of the tool, "Limits").
//
// It is a child of the container it covers, a button's background or a whole indicator, and
// fills it: so it is in the container's own coordinates and goes where the container goes.
// It lies over what the container draws, its state layer too (z 1 in the style's
// ButtonContainer), as the original's side draws over everything of its component, and takes
// no input. Give it the container as its parent, or write it into the component:
//
//     CornerSlit {
//         parent: button.background
//     }
//
// Used by button_group/MarkedConnectedGroup.qml, split_button/MarkedSplitButton.qml,
// menu/group_hover_leave.qml and linear_wavy/MarkedLinear.qml, where in the last what it shows
// is no corner: the stop indicator at the end of the track and the round end of the line.

import QtQuick

Item {
    id: root

    // Whether the slit is at the right end; at the left one otherwise
    property bool atEnd: true
    // How wide the slit is: CORNER_SLIT_DP of CornerSlit.kt
    readonly property real slit: 1

    anchors.fill: parent
    z: 2

    Rectangle {
        anchors.fill: parent
        anchors.leftMargin: root.atEnd ? 0 : root.slit
        anchors.rightMargin: root.atEnd ? root.slit : 0
        color: "#ffffff"
    }
}
