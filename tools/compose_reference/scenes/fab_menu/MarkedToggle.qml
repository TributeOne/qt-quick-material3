// SPDX-License-Identifier: BSD-3-Clause

// The series fab_menu/toggle_*: the style's ToggleFloatingActionButton twice on a white box
// of 240 by 120, each in the middle of one half of it, as on the original's side
// (FabMenuScenes.kt). The trigger checks both, or unchecks them.
//
// - The first button's container has the marker color of `container` in every state, where
//   the style mixes two colors by the progress: where the container is and how large. Its
//   icon is backed by a block in the marker color of `icon` that fills iconItem, as the
//   original's side puts a block in the place of the icon: an icon is no block of one
//   color. The block is antialiased, since the style rounds no size to whole device pixels.
// - The second button's container has the marker color of `corner` and is covered but for a
//   slit of 1 at its end, as shared/CornerSlit.qml leaves one, which has the formula of
//   what such a slit shows: the slit's height is the container's less what the two corners
//   at that end take, so with the container's height from the first button it says how
//   round the corners are. The cover is the scene's own: a child of the container that
//   reaches beyond it at the three other sides and is antialiased. The container's size is
//   no whole number of device pixels on its way, and a cover of exactly its size, drawn on
//   whole pixels, leaves a rim of it free. The button has no icon: the cover lies under
//   the content.
//
// The shadow is the style's, as the original's side keeps the original's: over white a
// shadow is far from every marker.
//
// check: whether the trigger checks the buttons; it unchecks them otherwise.
// sizeVariant: that of both buttons.
//
// Not compared by these scenes: the colors, the shadow, the state layer and the icon's
// change at half of the way. Not covered: another contentAlignment than the default and a
// mirrored layout.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // How far the cover of the slit reaches beyond the container
    readonly property real beyond: 8
    property bool check: true
    readonly property bool checked: scene.check === scene.triggered
    property int sizeVariant: ToggleFloatingActionButton.Baseline
    // How wide the slit is: CORNER_SLIT_DP of CornerSlit.kt
    readonly property real slit: 1

    markers: ({
            container: "#FF00FF",
            icon: "#00FFFF",
            corner: "#FFFF00"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Item {
        height: 120
        width: 120

        ToggleFloatingActionButton {
            id: followed

            anchors.alignWhenCentered: false
            anchors.centerIn: parent
            backgroundColor: scene.markers.container
            checked: scene.checked
            checkedBackgroundColor: scene.markers.container
            icon.name: "add"
            sizeVariant: scene.sizeVariant
        }
    }

    Rectangle {
        anchors.fill: parent
        antialiasing: true
        color: scene.markers.icon
        parent: followed.iconItem
    }

    Item {
        height: 120
        width: 120
        x: 120

        ToggleFloatingActionButton {
            id: slitted

            anchors.alignWhenCentered: false
            anchors.centerIn: parent
            backgroundColor: scene.markers.corner
            checked: scene.checked
            checkedBackgroundColor: scene.markers.corner
            sizeVariant: scene.sizeVariant
        }
    }

    Rectangle {
        antialiasing: true
        color: "#ffffff"
        height: parent.height + 2 * scene.beyond
        parent: slitted.background
        width: parent.width - scene.slit + scene.beyond
        x: -scene.beyond
        y: -scene.beyond
        z: 2
    }
}
