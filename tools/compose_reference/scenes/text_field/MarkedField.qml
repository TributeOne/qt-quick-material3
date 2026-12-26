// SPDX-License-Identifier: BSD-3-Clause

// The series text_field/*: the style's TextField, filled, empty and 200 wide, in the middle
// of a white box, as the original's side builds its field. It gets or loses the focus with
// the trigger: the label goes between its place in the field and its place at the top, and
// the line at the bottom between its two widths.
//
// The label's text is a row of dashes, as on the original's side: letters are no block of
// one color, a line of dashes is a bar that lies where the label lies and is as long as the
// label is wide, at every size of its letters. Its marker color is set on the text of the
// field's labelItem, the first child of that box, and the line's on the field's
// indicatorItem; the style has both items for measuring, and a field has no color
// properties for them. The fill is white, the scene's background: the line lies on its
// lower edge, and a part is measured over one background. The cursor is not shown: the
// original's side gives its field the focus without one, and the edges of a cursor in the
// theme's color are close enough to a marker to be taken for a part.
//
// Not compared by these scenes: the colors of the label and of the line, which the markers
// switch off. Not covered either: the outline of an outlined field and the gap its label
// opens in it (an outline's stroke lies inside its box, so the box does not show its
// width; the line of this field is moved by the same spring), the hint, a prefix, the
// supporting text, a field with a text, an error and a disabled field.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the field has the focus at the start
    property bool focused: false
    readonly property Text labelText: field.labelItem === null ? null : field.labelItem.children[0] as Text
    readonly property bool wanted: scene.focused !== scene.triggered

    function giveFocus() {
        if (scene.wanted)
            field.forceActiveFocus();
        else
            field.focus = false;
    }

    markers: ({
            label: "#FF00FF",
            indicator: "#00FFFF"
        })

    Component.onCompleted: scene.giveFocus()
    onWantedChanged: scene.giveFocus()

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    TextField {
        id: field

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        cursorColor: "#00000000"
        fillColor: "#ffffff"
        filled: true
        labelText: "\u2014\u2014\u2014"
        width: 200
    }

    Binding {
        property: "color"
        target: scene.labelText
        value: scene.markers.label
        when: scene.labelText !== null
    }

    Binding {
        property: "color"
        target: field.indicatorItem
        value: scene.markers.indicator
    }
}
