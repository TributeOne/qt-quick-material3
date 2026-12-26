// SPDX-License-Identifier: BSD-3-Clause

// The scenes loading_indicator/indeterminate and contained_indeterminate: an
// indeterminate loading indicator, centered, at time points of its
// animation; the time counts from the scene's creation. The part indicator
// is the box of the active indicator, whatever shape is drawn in it at the
// time; the part container is the container of a contained indicator.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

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
        indeterminate: true
    }
}
