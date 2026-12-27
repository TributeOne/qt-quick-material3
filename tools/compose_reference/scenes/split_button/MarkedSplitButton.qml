// SPDX-License-Identifier: BSD-3-Clause

// The series split_button/*: the style's SplitButton in the middle of a white box, without a
// label and with an icon in its trailing button, as on the original's side, whose leading
// button has no content and whose trailing one a box of its icon's size: both buttons are 48
// wide in the small size and 96 in the large one. One of the two buttons is followed
// (SplitButtonScenes.kt).
//
// - What is followed is the shape of that button at its inner end, the end of the leading
//   button and the start of the trailing one: its container has the marker color in every
//   state, without the state layer of a press (a transparent overlayColor), as the original's
//   side has no ripple, and is covered but for a slit there, whose height says how round the
//   two inner corners are (shared/CornerSlit.qml). The other button has the color of the
//   original's side: the antialiased edge of a button in the theme's primary would be close
//   enough to the marker to be taken for the part.
// - Of the trailing button its icon is followed too, which the style moves by the optical
//   offset of the shape. An icon is no block of one color, so it is backed by one, as the
//   original's side puts a block in its place: a rectangle in the marker color that fills
//   trailingIconItem, a child of the item it fills, so it lies over what that item draws and
//   goes where it goes. It lies over the cover of the slit, which is a child of the
//   container. The rectangle is antialiased, which one without a radius is not by itself:
//   the style does not round the offset to whole device pixels, and a block whose edges are
//   put on whole pixels would not show where between two of them the icon is.
// - The layer of the checked trailing button, the content color at 0.1 over the container,
//   has the corner's marker color at that same 0.1 (#1AFF00FF), as the original's side gives
//   its button that content color and keeps the layer's alpha: what the slit shows stays in
//   one color. An opaque layer would paint the antialiased edge of the shape a second time
//   at full strength, and the slit would come out higher than the shape is.
//
// The colors are set on the parts the style has for measuring: each button's background and
// checkedLayerItem.
//
// followTrailing: whether the trailing button is followed, and its icon with it; the leading
// one otherwise.
// held: whether the trigger holds the followed button down. It sets the button's down, which
// is what its shape reads (SplitButtonPart.qml: pressed: control.down), and never lets go:
// the original's side puts a finger down and leaves it there. A scene with a gesture does
// not hold: the finger of its track presses and lets go.
// checkable, checked: those of the SplitButton.
//
// Not covered by these scenes: the trailing button in the large size (its icon of 38, its
// padding of 29 and its checked shape at a height of 96), the sizes XS, M and XL, and the
// widths of the two buttons, which the scenes of the leading button do not check.

import QtQuick
import QtQuick.Templates as T
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    readonly property color beside: "#00FF00"
    property alias checkable: split.checkable
    property alias checked: split.checked
    readonly property T.AbstractButton followed: {
        return scene.followTrailing ? scene.trailing : scene.leading;
    }
    property bool followTrailing: true
    property bool held: false
    readonly property T.AbstractButton leading: split.leadingItem as T.AbstractButton
    property alias sizeVariant: split.sizeVariant
    readonly property T.AbstractButton trailing: split.trailingItem as T.AbstractButton

    markers: scene.followTrailing ? {
        corner: "#FF00FF",
        icon: "#00FFFF"
    } : {
        corner: "#FF00FF"
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    SplitButton {
        id: split

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        trailingIconName: "keyboard_arrow_down"
    }

    CornerSlit {
        atEnd: !scene.followTrailing
        parent: scene.followed.background
    }

    Rectangle {
        anchors.fill: parent
        antialiasing: true
        color: "#00FFFF"
        parent: split.trailingIconItem
        visible: scene.followTrailing
    }

    Binding {
        property: "color"
        target: scene.leading.background
        value: scene.followTrailing ? scene.beside : "#FF00FF"
    }

    Binding {
        property: "color"
        target: scene.trailing.background
        value: scene.followTrailing ? "#FF00FF" : scene.beside
    }

    Binding {
        property: "overlayColor"
        target: scene.followed.background
        value: "#00000000"
    }

    Binding {
        property: "color"
        target: split.checkedLayerItem
        value: "#1AFF00FF"
        when: split.checkedLayerItem !== null
    }

    Binding {
        property: "down"
        target: scene.followed
        value: true
        when: scene.held && scene.triggered
    }
}
