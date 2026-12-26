// SPDX-License-Identifier: BSD-3-Clause

// The series filter_chip/*: the style's FilterChip in the middle of a white box, selected or
// not with the trigger. Its container has its marker color in both values, as the original's
// side gives it to its chip, so that the pictures show how wide the chip is while the room of
// the check mark opens and closes. The color is set on the container, the chip's background,
// which the style has for measuring: on its fill, which a chip that is not selected does not
// have, and on its side, which a selected chip does not have, so that neither comes or goes
// in another color. The chip has no color properties of its own.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property ChipContainer container: control.background as ChipContainer
    // Whether the chip is selected at the start
    property bool selected: false

    markers: ({
            container: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    FilterChip {
        id: control

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        checked: scene.selected !== scene.triggered
        text: "Label"
    }

    Binding {
        property: "fillColor"
        target: scene.container
        value: scene.markers.container
    }

    Binding {
        property: "sideColor"
        target: scene.container
        value: scene.markers.container
    }
}
