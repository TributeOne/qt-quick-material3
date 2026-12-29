// SPDX-License-Identifier: BSD-3-Clause

// The scenes sliver_app_bar/*: a SliverAppBar over a Flickable that fills the scene, scrolled
// by offset from the start on. A block in primaryContainer, 1000 high, stands for its content.
// The part container is the bar's background, content is no part; expanded_title is the title
// under the toolbar and title the one in it.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property real offset: 0
    property alias bar: bar
    property bool mirrored: false

    // the background of a small bar that is going reaches out of the scene
    parts: bar.y < 0 ? {
        title: text(bar.titleItem)
    } : bar.expandedTitleItem ? {
        container: surface(bar.background),
        expanded_title: text(bar.expandedTitleItem)
    } : {
        container: surface(bar.background),
        title: text(bar.titleItem)
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flickable {
        id: flickable

        anchors.fill: parent
        clip: true
        contentHeight: 1000
        contentY: scene.offset

        Rectangle {
            color: scene.Theme.colorScheme.primaryContainer
            height: 1000
            width: flickable.width
        }
    }

    SliverAppBar {
        id: bar

        LayoutMirroring.enabled: scene.mirrored
        scrollTarget: flickable
        title: "Title"
    }
}
