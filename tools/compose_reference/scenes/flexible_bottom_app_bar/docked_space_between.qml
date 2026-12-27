// SPDX-License-Identifier: BSD-3-Clause

// The style's FlexibleBottomAppBar, white and 239 wide, at the left of a white box of 240,
// with three items of 48 by 48 in its default arrangement, as on the original's side
// (FloatingToolbarScenes.kt, dockedScene): the first item at the start, the last at the end
// and the same room between each two. Nothing moves: the scene is still, and what is
// compared is where the items are. The bar is given nothing of a window's insets, and no
// height: it is as high as the style makes it, which is the scene's height, 64.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    markers: ({
            first: "#FF00FF",
            second: "#00FFFF",
            third: "#FFFF00"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    FlexibleBottomAppBar {
        containerColor: "#ffffff"
        primary: false
        width: 239

        Rectangle {
            antialiasing: true
            color: scene.markers.first
            height: 48
            width: 48
        }

        Rectangle {
            antialiasing: true
            color: scene.markers.second
            height: 48
            width: 48
        }

        Rectangle {
            antialiasing: true
            color: scene.markers.third
            height: 48
            width: 48
        }
    }
}
