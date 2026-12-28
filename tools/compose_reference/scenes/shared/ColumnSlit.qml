// SPDX-License-Identifier: BSD-3-Clause

// Shows what a component draws in one column of it, as Modifier.columnSlit of CornerSlit.kt
// on the original's side does: everything else of the component is covered with white but a
// vertical slit of `slit` that begins `at` from the component's left edge. The slit goes over
// the full height, or, with `rows`, over that much from `from` below the upper edge on, for a
// component that crosses the column twice (a circle). What is left of a marker color is what
// the component draws in that column, and its box says where that is and how high: of a line
// that is a wave, how far from the middle the wave is at that place, which changes as the
// wave moves on and as it grows or flattens; and whether a line reaches the place at all.
//
// It is a child of the component it covers and fills it: so it is in the component's own
// coordinates, lies over what the component draws and takes no input.
//
//     LinearWavyProgressIndicator {
//         ColumnSlit {
//             at: 10
//         }
//     }
//
// Used by linear_wavy/MarkedLinear.qml, linear_wavy/indeterminate.qml,
// circular_wavy/MarkedCircular.qml and menu/MarkedEntries.qml.

import QtQuick

Item {
    id: root

    // Where the slit begins, from the left edge of the component
    property real at: 0
    // How high the slit is, from `from` on; down to the lower edge when negative
    property real rows: -1
    // How wide the slit is: CORNER_SLIT_DP of CornerSlit.kt
    readonly property real slit: 1
    // Where the slit begins, from the upper edge of the component
    property real from: 0

    anchors.fill: parent
    z: 2

    Rectangle {
        color: "#ffffff"
        height: root.height
        width: root.at
    }

    Rectangle {
        color: "#ffffff"
        height: root.height
        width: root.width - x
        x: root.at + root.slit
    }

    Rectangle {
        color: "#ffffff"
        height: root.from
        width: root.slit
        x: root.at
    }

    Rectangle {
        color: "#ffffff"
        height: root.height - y
        visible: root.rows >= 0
        width: root.slit
        x: root.at
        y: root.from + Math.max(0, root.rows)
    }
}
