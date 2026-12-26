// SPDX-License-Identifier: BSD-3-Clause

// The series segmented_button/*: the style's SegmentedButton of two segments, 200 wide, in
// the middle of a white box, whose first segment is selected or not with the trigger: its
// check comes or goes, and its label moves aside or back. The button has a width of its
// own, as the original's side gives its row one: without it the style's button grows at
// once when a check comes, which is no motion to compare.
//
// Neither a check mark nor a text is a block of one color, so each is backed by one, as the
// original's side puts a block in the place of each: a rectangle in the marker color that
// fills the first segment's iconItem, the square of the check, and one that fills its
// labelItem, the lines of the label. Each is a child of the item it fills and lies over
// what that item draws, so it is moved, scaled and faded with it, and nothing of what moves
// is changed. The style has both items for measuring; iconItem is null while there is no
// check.
//
// The containers of the segments, the outline around them and the divider between them
// have the color of the original's side, in both values: the check fades in while it
// grows, and over this color, just farther than a half from its marker, it is found from an
// opacity of 1/128 on (m3series/measure.py, steps 1 and 3; navigation_bar/MarkedBar.qml).
// A line of the outline's own color over it would be close enough to the marker to be
// taken for the check, and so would the letters of the second label, which are not drawn.
// The colors are set on the parts the style has for measuring: each segment's background,
// the button's background, which is the outline, and dividerAt(0).
//
// Not compared by these scenes: the opacity of the check and the colors of the segment.
// What is followed is where the boxes of the check and of the label are and how large.
// Not covered either: a segment with an icon of its own, which fades into the check, a
// segment without a label, multiple selection, and a disabled segment.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property color container: "#FF80FF"
    property Item divider: null
    // The segment that is followed, and the other one
    property SegmentedButtonSegment first: null
    property SegmentedButtonSegment second: null
    // Whether the first segment is selected at the start
    property bool selected: false

    markers: ({
            check: "#FF00FF",
            label: "#00FFFF"
        })

    Component.onCompleted: {
        scene.first = bar.itemAt(0) as SegmentedButtonSegment;
        scene.second = bar.itemAt(1) as SegmentedButtonSegment;
        scene.divider = bar.dividerAt(0);
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    SegmentedButton {
        id: bar

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        emptySelectionAllowed: true
        selected: scene.selected !== scene.triggered ? [0] : []
        width: 200

        ButtonSegment {
            label: "Label"
        }

        ButtonSegment {
            label: "B"
        }
    }

    Rectangle {
        anchors.fill: parent
        color: scene.markers.check
        parent: scene.first === null ? null : scene.first.iconItem
    }

    Rectangle {
        anchors.fill: parent
        color: scene.markers.label
        parent: scene.first === null ? null : scene.first.labelItem
    }

    Binding {
        property: "color"
        target: scene.first === null ? null : scene.first.background
        value: scene.container
        when: scene.first !== null
    }

    Binding {
        property: "color"
        target: scene.second === null ? null : scene.second.background
        value: scene.container
        when: scene.second !== null
    }

    Binding {
        property: "color"
        target: scene.second === null ? null : scene.second.labelItem
        value: "#00000000"
        when: scene.second !== null
    }

    Binding {
        property: "color"
        target: bar.background
        value: scene.container
    }

    Binding {
        property: "color"
        target: scene.divider
        value: scene.container
        when: scene.divider !== null
    }
}
