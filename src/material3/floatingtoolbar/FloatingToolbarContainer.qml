// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the container
// of its floating toolbars (commonMain/androidx/compose/material3/FloatingToolbar.kt) in the
// shape of their tokens (commonMain/androidx/compose/material3/tokens/
// FloatingToolbarTokens.kt). Copyright 2024 The Android Open Source Project. Used under the
// Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The container of a floating toolbar, and nothing an app uses: the fill in the full shape
// (FloatingToolbar.kt:669-670, 1502-1508, 1687-1691; tokens/FloatingToolbarTokens.kt:36-37)
// and, for a toolbar beside a floating action button, the shadow of its elevation
// (:655-666, 1681-1688). A toolbar without a button has no elevation (:640, 646), so the
// shadow is made when there is first one to draw. It is the style's ElevationShadow, the
// original's shadow and not Android's.
Rectangle {
    id: root

    property real elevation: 0
    property color shadowColor: root.Theme.colorScheme.shadow
    property ElevationShadow shadow: null

    function makeNeeded(): void {
        if (root.elevation > 0 && root.shadow === null)
            root.shadow = shadowComponent.createObject(root) as ElevationShadow;
    }

    radius: Math.min(root.width, root.height) / 2
    onElevationChanged: root.makeNeeded()
    Component.onCompleted: root.makeNeeded()

    Component {
        id: shadowComponent

        ElevationShadow {
            anchors.fill: parent
            z: -1
            radius: root.radius
            elevation: root.elevation
            color: root.shadowColor
        }
    }
}
