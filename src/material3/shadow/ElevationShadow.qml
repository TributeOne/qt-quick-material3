// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the shadow its Material paints for an elevation
// (material.dart, rendering/proxy_box.dart), as the framework's engine draws it with Skia
// (shadow/physicalshadow.h).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The shadow of a surface at an elevation. It lies behind the surface, fills it and is
// given its shape:
//
//     Item {
//         ElevationShadow {
//             anchors.fill: surface
//             radius: surface.radius
//             elevation: Elevations.level3
//             color: Theme.colorScheme.shadow
//         }
//         Rectangle {
//             id: surface
//             radius: Shapes.medium
//             color: Theme.colorScheme.surfaceContainerLow
//         }
//     }
//
// It is the shadow the source's Material draws (material.dart:915-920), which is the
// engine's Canvas.drawShadow (flutter: rendering/proxy_box.dart:2338): a faint black
// ambient shadow around the surface and, over it, a spot shadow in a tone of color that
// lies lower by the elevation and has a softer edge the higher the surface is. The fixed
// table of box shadows, kElevationToShadow (shadows.dart), is something else and not this.
//
// The shadow is drawn outside of the item: to the left and to the right by 4/3 of the
// elevation, above by half of the elevation, below by 7/3 of the elevation. An item above
// that clips cuts it off. Under the surface the shadow is drawn too, so a surface that is
// not opaque shows it, as in the source.
//
// Without an elevation, and with a transparent color, nothing is drawn. A change of the
// elevation is not animated here: the source's Material animates it over 200 ms with the
// curve fastOutSlowIn (material.dart:205, 544-545; constants.dart:39), which is for the
// control that sets the elevation to do.
Item {
    id: root

    // The elevation of the surface, in the units of the scene, as Elevations has them
    property real elevation: 0

    // The shadow color: the color scheme's shadow (material.dart:460). The layers take
    // their shares of its alpha.
    property color color: "#00000000"

    // The corner radii of the surface, as those of Rectangle: a corner without a radius of
    // its own has radius. Radii that are too long for the item are scaled down together,
    // which makes Shapes.full a stadium.
    property real radius: 0
    property real topLeftRadius: root.radius
    property real topRightRadius: root.radius
    property real bottomLeftRadius: root.radius
    property real bottomRightRadius: root.radius

    ShadowLayers {
        id: layers

        elevation: root.elevation
        color: root.color
        devicePixelRatio: root.Screen.devicePixelRatio
    }

    ShaderEffect {
        readonly property vector4d ambientColor: layers.ambientColor
        readonly property vector4d spotColor: layers.spotColor
        readonly property vector4d ramps: layers.ramps
        readonly property point spotOffset: layers.spotOffset
        readonly property size surfaceSize: Qt.size(root.width, root.height)
        readonly property size drawnSize: Qt.size(width, height)
        readonly property point surfaceOrigin: Qt.point(layers.leftMargin, layers.topMargin)
        readonly property vector4d cornerRadii: layers.cornerRadii(surfaceSize, root.topLeftRadius, root.topRightRadius, root.bottomLeftRadius, root.bottomRightRadius)

        x: -layers.leftMargin
        y: -layers.topMargin
        width: root.width + layers.leftMargin + layers.rightMargin
        height: root.height + layers.topMargin + layers.bottomMargin
        visible: layers.drawn
        fragmentShader: "qrc:/qt/qml/Material3/shadow/elevationshadow.frag.qsb"
    }
}
