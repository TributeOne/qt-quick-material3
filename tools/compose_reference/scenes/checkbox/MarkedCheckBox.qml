// SPDX-License-Identifier: BSD-3-Clause

// The series checkbox/*: the style's CheckBox in the middle of a white box, checked or not
// with the trigger. Its check mark has its marker color in both values, as the original's
// side gives it to its Checkbox, so that the pictures show how much of the mark is drawn.
// The color is set on the fill of the indicator's checkItem, the shape that draws the
// mark, which the style has for measuring: the style fills the outline of the mark's stroke
// (a stroke's flat cap is not smoothed by the renderer of curves), so the path's fill is
// the mark's color. The path is the first object of the shape, found once the scene is
// complete. The check box has no color properties of its own, and a
// marker is no color of a scheme.
//
// The fill of the box has the color of the scene's background in both values and its side
// is not shown, as on the original's side: their own colors go between none and the primary
// color under the mark, through greys that are as close to the marker as they are far from
// it, and a mark cannot be measured over a background that changes.
//
// Not compared by these scenes: the colors. The mark's own fade is switched off by the
// marker, and the fill and the side of the box are not shown. Not covered either: the dash
// of a box that is partly checked and the way between the check and the dash, a disabled
// box, the shrinking of the box by a pixel on its way, and the reaction.

import QtQuick
import QtQuick.Shapes
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the box is checked at the start
    property bool checked: false
    readonly property CheckBoxIndicator indicator: control.indicator as CheckBoxIndicator
    // The path of the mark, the outline of its stroke
    property ShapePath stroke: null

    markers: ({
            mark: "#FF00FF"
        })

    Component.onCompleted: scene.stroke = (scene.indicator.checkItem as Shape).data[0] as ShapePath

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    CheckBox {
        id: control

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        checked: scene.checked !== scene.triggered
    }

    Binding {
        property: "fillColor"
        target: scene.stroke
        value: scene.markers.mark
        when: scene.stroke !== null
    }

    Binding {
        property: "color"
        target: scene.indicator.boxItem
        value: "#ffffff"
    }

    Binding {
        property: "visible"
        target: scene.indicator.sideItem
        value: false
    }
}
