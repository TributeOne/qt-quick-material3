// SPDX-License-Identifier: BSD-3-Clause

// The scenes loading_indicator/determinate_* and contained_determinate_*: a
// loading indicator at one value, centered. The part indicator is the box of
// the active indicator, the square in the middle that the shape is drawn in;
// the part container is the container of a contained indicator.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    required property real value
    property bool contained: false

    parts: scene.contained ? ({
            container: surface(indicator.background),
            indicator: surface(indicator.indicatorItem)
        }) : ({
            indicator: surface(indicator.indicatorItem)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    LoadingIndicator {
        id: indicator

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        contained: scene.contained
        value: scene.value
    }
}
