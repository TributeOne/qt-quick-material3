// SPDX-License-Identifier: BSD-3-Clause

// The circle of a RefreshIndicator under a finger that has pulled the list by 30, 67 and 100 % of
// the way: the indicator is told of the pull as by a scroller of an app's. The part is the
// circle's surface, where the upper edge does not cut it off.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property real share: Number(scene.sceneState.slice(-3)) / 100

    parts: scene.share > 0.5 ? ({
            circle: surface((indicator.indicatorItem as RefreshProgressIndicator).background)
        }) : ({})

    Component.onCompleted: {
        indicator.dragging = true;
        indicator.dragDistance = scene.share * indicator.height / 4;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Flickable {
        id: list

        anchors.fill: parent
    }

    RefreshIndicator {
        id: indicator

        anchors.fill: list
        target: list
    }
}
