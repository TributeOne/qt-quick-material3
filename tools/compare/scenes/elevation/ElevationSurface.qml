// SPDX-License-Identifier: BSD-3-Clause

// The scenes elevation/level_0 to level_5: one surface of 64 x 48 with the
// medium shape at one elevation level, centered, over its shadow. In the
// state "tinted" the surface color has the surface tint laid over it by the
// level; in "plain" it is the surface color as it is. The part surface is the
// surface.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    required property real elevation
    readonly property bool tinted: scene.sceneState === "tinted"

    parts: ({
            surface: surface(box)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    ElevationShadow {
        anchors.fill: box
        color: scene.Theme.colorScheme.shadow
        elevation: scene.elevation
        radius: box.radius
    }

    Rectangle {
        id: box

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        color: scene.tinted ? ElevationOverlay.applySurfaceTint(scene.Theme.colorScheme.surface, scene.Theme.colorScheme.surfaceTint, scene.elevation) : scene.Theme.colorScheme.surface
        height: 48
        radius: Shapes.medium
        width: 64
    }
}
