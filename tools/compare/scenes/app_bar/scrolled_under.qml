// SPDX-License-Identifier: BSD-3-Clause

// The app bar of app_bar/title, scrolled under: surfaceContainer with the
// surface tint at the elevation 3. The original's bar learns it from the
// scroll state above it; here scrolledUnder is set. Parts as in
// app_bar/title.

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
        scrolledUnder: true
    }
}
