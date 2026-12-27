// SPDX-License-Identifier: BSD-3-Clause

// The series button_group/press_first, press_middle, tap_short, release_from_rest and
// press_again_on_the_way_back: the style's MaterialButtonGroup of three FilledButtons in the
// middle of a white box. A button that is pressed grows and its neighbors give way; what is
// followed is where the three containers are and how wide.
//
// Each button has a width of its own and no label, as on the original's side: 60, 80 and 60,
// with which the growths at rest are whole numbers on both sides (ButtonGroupScenes.kt). The
// width is the button's implicit width, which is what the group asks a child for. Each
// container has its marker color, and a press has no state layer (a transparent
// overlayColor), as the original's side has no ripple: a pressed container stays in one
// color.
//
// held: the button that the trigger holds down, 0 to 2, or -1 for none. The trigger sets the
// button's down, which is what the group reads of a child (buttongrouplayout.cpp,
// pressProperty), and never lets go: the original's side puts a finger down and leaves it
// there. A scene with a gesture has no held button: the finger of its track presses and lets
// go.
//
// pressAgainBelow: with a width above 0 the scene itself presses the first button a second
// time, once: when the button is narrower than this after it was wider than `grown`, so on
// its way back. It sets the button's down, after the step of the clock in which the width
// was seen (Qt.callLater), as the original's side sends its second press in the frame in
// which it sees that width (ButtonGroupScenes.kt, which has the numbers).
//
// Not compared by these scenes: the colors, the state layer, which is off, and the shape of
// a button. What is followed is where the three containers are and how wide.
// Not covered: a child with a weight, a mirrored layout, a growth that a neighbor's
// compression limit cuts, and the menu of what does not fit.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the first button has been as wide as `grown`, and whether it is pressed again
    property bool again: false
    readonly property real grown: 68.5
    property bool hasGrown: false
    property int held: -1
    property real pressAgainBelow: 0

    function pressAgain(): void {
        scene.again = true;
    }

    markers: ({
            first: "#FF00FF",
            second: "#00FFFF",
            third: "#FFFF00"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    MaterialButtonGroup {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent

        FilledButton {
            id: firstButton

            backgroundColor: scene.markers.first
            implicitWidth: 60
            overlayColor: "#00000000"
        }

        FilledButton {
            id: secondButton

            backgroundColor: scene.markers.second
            implicitWidth: 80
            overlayColor: "#00000000"
        }

        FilledButton {
            id: thirdButton

            backgroundColor: scene.markers.third
            implicitWidth: 60
            overlayColor: "#00000000"
        }
    }

    Binding {
        property: "down"
        target: firstButton
        value: true
        when: (scene.held === 0 && scene.triggered) || scene.again
    }

    Connections {
        function onWidthChanged(): void {
            if (scene.pressAgainBelow <= 0 || scene.again)
                return;
            if (firstButton.width >= scene.grown)
                scene.hasGrown = true;
            else if (scene.hasGrown && firstButton.width < scene.pressAgainBelow)
                Qt.callLater(scene.pressAgain);
        }

        target: firstButton
    }

    Binding {
        property: "down"
        target: secondButton
        value: true
        when: scene.held === 1 && scene.triggered
    }

    Binding {
        property: "down"
        target: thirdButton
        value: true
        when: scene.held === 2 && scene.triggered
    }
}
