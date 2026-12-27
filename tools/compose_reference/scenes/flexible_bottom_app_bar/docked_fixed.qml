// SPDX-License-Identifier: BSD-3-Clause

// The style's FlexibleBottomAppBar, white and 239 wide, at the left of a white box of 240,
// with five items of 12 by 48 in the arrangement FlexibleFixed, as on the original's side
// (FloatingToolbarScenes.kt, dockedScene): the items 32 apart and together in the middle.
// Nothing moves: the scene is still, and what is compared is where the items are. The bar is
// given nothing of a window's insets, and no height: it is as high as the style makes it,
// which is the scene's height, 64.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property list<color> colors: ["#FF00FF", "#00FFFF", "#FFFF00", "#FF0000", "#0000FF"]

    markers: ({
            first: "#FF00FF",
            second: "#00FFFF",
            third: "#FFFF00",
            fourth: "#FF0000",
            fifth: "#0000FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    FlexibleBottomAppBar {
        containerColor: "#ffffff"
        horizontalArrangement: FlexibleBottomAppBar.FlexibleFixed
        primary: false
        width: 239

        Repeater {
            model: scene.colors.length

            Rectangle {
                required property int index

                antialiasing: true
                color: scene.colors[index]
                height: 48
                width: 12
            }
        }
    }
}
