// SPDX-License-Identifier: BSD-3-Clause

// The scenes top_app_bar/color_*: the fill of the style's AppBar when content goes under it and
// when it leaves it. The colors of the bar are its color scheme's, which has no marker. So two
// blocks, as large as the original's bars, are drawn from the fill that the style's bar has: how
// far that is between its two ends, read from the bar itself, is how far each block is between
// its own two, mixed as the original mixes two colors (in Oklab, in which the grey of the
// lightness l has the linear value l^3). The lower block goes between white and the marker, the
// upper one crosses the middle of the two with the first step (TopAppBarScenes.kt, colorScene).

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether content is under the bar at the start
    property bool under: false
    readonly property color restColor: scene.Theme.colorScheme.surface
    readonly property color underColor: ElevationOverlay.applySurfaceTint(scene.Theme.colorScheme.surfaceContainer, scene.Theme.colorScheme.surfaceTint, Elevations.level2)
    readonly property real share: (scene.restColor.r - (bar.background as Rectangle).color.r) / (scene.restColor.r - scene.underColor.r)

    function lightness(grey: real): real {
        return Math.cbrt(grey <= 0.04045 ? grey / 12.92 : Math.pow((grey + 0.055) / 1.055, 2.4));
    }

    function mixed(rest: color, under: color): color {
        const from = scene.lightness(rest.r);
        const linear = Math.pow(from + (scene.lightness(under.r) - from) * scene.share, 3);
        const grey = linear <= 0.0031308 ? 12.92 * linear : 1.055 * Math.pow(linear, 1 / 2.4) - 0.055;
        return Qt.rgba(grey, grey, grey, 1);
    }

    markers: ({
            container: "#000000"
        })

    AppBar {
        id: bar

        primary: false
        scrolledUnder: scene.under !== scene.triggered
        toolbarHeight: 64
        width: parent.width
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        color: scene.under ? scene.mixed("#ffffff", "#7f7f7f") : scene.mixed("#808080", scene.markers.container)
        height: 64
        width: parent.width
    }

    Rectangle {
        color: scene.mixed("#ffffff", scene.markers.container)
        height: 64
        width: parent.width
        y: 72
    }
}
