// SPDX-License-Identifier: BSD-3-Clause

// The series button_group/connected_*: the style's connected MaterialButtonGroup of three
// FilledButtons in the middle of a white box, each 72 wide and without a label, as on the
// original's side. What is followed is the shape of the leading button at its inner end:
// its container has the marker color in every state, without the state layer of a press (a
// transparent overlayColor), as the original's side has no ripple, and is covered but for a
// slit there, whose height says how round the two inner corners are (shared/CornerSlit.qml).
// The other two buttons have the color of the original's side in every state: the
// antialiased edge of a button in the theme's primary would be close enough to the marker to
// be taken for the part.
//
// checkable: whether the buttons are toggle buttons of which at most one is checked, as the
// buttons of a connected group are as a rule (MaterialButtonGroup.qml); none is checked at
// first. A click on the leading one then checks it. Without it nothing is ever checked, as
// on the original's side, whose toggle button is then one that is never told to be checked:
// a button that is let go goes back to the shape it had.
//
// held: whether the trigger holds the leading button down. It sets the button's down, which
// is what the group reads of a child (buttongrouplayout.cpp, pressProperty), and never lets
// go: the original's side puts a finger down and leaves it there. A scene with a gesture
// does not hold: the finger of its track presses and lets go.
//
// Not compared by these scenes: the colors and the state layer, which is off. What is
// followed is the height of the slit, which says how round the two inner corners of the
// leading button are.
// Not covered: the shapes of the middle and of the trailing button, the outer corners of
// the leading one, a mirrored layout, a group of which a button is checked at first, and a
// connected group whose children grow.

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    readonly property color beside: "#00FF00"
    property bool checkable: true
    property bool held: false

    markers: ({
            corner: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    MaterialButtonGroup {
        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        connected: true

        FilledButton {
            id: leading

            autoExclusive: scene.checkable
            backgroundColor: scene.markers.corner
            checkable: scene.checkable
            implicitWidth: 72
            overlayColor: "#00000000"
        }

        FilledButton {
            autoExclusive: scene.checkable
            backgroundColor: scene.beside
            checkable: scene.checkable
            implicitWidth: 72
            overlayColor: "#00000000"
        }

        FilledButton {
            autoExclusive: scene.checkable
            backgroundColor: scene.beside
            checkable: scene.checkable
            implicitWidth: 72
            overlayColor: "#00000000"
        }
    }

    CornerSlit {
        parent: leading.background
    }

    Binding {
        property: "down"
        target: leading
        value: true
        when: scene.held && scene.triggered
    }
}
