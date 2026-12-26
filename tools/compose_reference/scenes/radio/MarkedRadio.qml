// SPDX-License-Identifier: BSD-3-Clause

// The series radio/*: the style's RadioButton in the middle of a white box, selected or not
// with the trigger. Its dot has its marker color in both values, as the original's side
// gives it to its RadioButton, so that the pictures show how large the dot is. The color is
// set on the indicator's dotItem, the circle of the dot, which the style has for measuring
// and which is null until a dot is first seen. The style gives that circle its color anew
// with every step of the dot and of the color, so the marker is set again after each such
// change, before the picture is drawn; a radio button has no color properties of its own.
// The ring, which rests, is not shown: the original's side cuts it out of its picture,
// since its component draws the ring and the dot in one color.
//
// Not compared by these scenes: the color, which the marker switches off. Not covered
// either: the ring, a disabled button and the reaction.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property Rectangle dot: scene.indicator.dotItem as Rectangle
    readonly property RadioIndicator indicator: control.indicator as RadioIndicator
    // Whether the button is selected at the start
    property bool selected: false

    function mark() {
        if (scene.dot !== null && !Qt.colorEqual(scene.dot.color, scene.markers.dot))
            scene.dot.color = scene.markers.dot;
    }

    markers: ({
            dot: "#FF00FF"
        })

    onDotChanged: scene.mark()

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    RadioButton {
        id: control

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        checked: scene.selected !== scene.triggered
    }

    Connections {
        function onColorChanged() {
            scene.mark();
        }

        target: scene.dot
    }

    Binding {
        property: "visible"
        target: scene.indicator.ringItem
        value: false
    }
}
