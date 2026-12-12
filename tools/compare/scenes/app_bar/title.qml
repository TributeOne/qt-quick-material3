// SPDX-License-Identifier: BSD-3-Clause

// An app bar with the title "Title" alone, over the whole scene, 360 x 56.
// On ios the title stands in the middle, on android 16 from the start
// (centerTitle by platform). The part container is the bar's background,
// title the line of the title.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(bar.background),
            title: text(bar.titleItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    AppBar {
        id: bar

        width: parent.width
        title: "Title"
    }
}
