// SPDX-License-Identifier: BSD-3-Clause

// The scenes top_app_bar/snap_*: the style's SliverAppBar, floating with snap, over a list in a
// white box, scrolled by the gesture of its track, which the capture program plays. The bar is
// 64 high, as the original's, where the style's small bar is 56. It has no title.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    markers: ({
            container: "#000000"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Flickable {
        id: list

        anchors.fill: parent
        contentHeight: 2000
    }

    SliverAppBar {
        id: bar

        floating: true
        primary: false
        scrollTarget: list
        snap: true
        toolbarHeight: 64

        // the bar's own fill has a tint of the scheme while content is under it
        background: Rectangle {
            color: scene.markers.container
        }
    }
}
