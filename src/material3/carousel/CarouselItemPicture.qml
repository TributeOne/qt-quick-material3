// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the Material that its CarouselView puts around an item
// (carousel.dart:681-686).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// What is painted for one item of a CarouselView that is seen: its surface with the shadow and,
// cut to the surface, the item itself, out of the picture of all of them (CarouselView.qml). Not
// for apps. CarouselFlow makes it, places it and uses it again for the next item.
Item {
    id: root

    required property CarouselFlow flow

    readonly property CarouselView carousel: root.flow as CarouselView

    // The parts, for tests
    readonly property alias surface: surface
    readonly property alias clipped: clipped

    Loader {
        anchors.fill: parent
        active: root.carousel.elevation > 0

        sourceComponent: ElevationShadow {
            color: root.Theme.colorScheme.shadow
            elevation: root.carousel.elevation
            radius: root.carousel.radius
        }
    }

    Rectangle {
        id: surface

        anchors.fill: parent
        color: root.carousel.backgroundColor
        radius: root.carousel.radius
        // The place is between two pixels most of the time while it moves
        antialiasing: true
    }

    ShaderEffect {
        id: clipped

        // one unit around the item for its antialiased edge
        readonly property real margin: 1
        readonly property real radius: root.carousel.radius
        readonly property size itemSize: Qt.size(clipped.width, clipped.height)
        readonly property point shapeOrigin: Qt.point(clipped.margin, clipped.margin)
        readonly property size shapeSize: Qt.size(root.width, root.height)
        readonly property point pictureOrigin: Qt.point(root.x - clipped.margin - root.carousel.pictureRect.x, root.y - clipped.margin - root.carousel.pictureRect.y)
        readonly property size pictureSize: Qt.size(root.carousel.pictureRect.width, root.carousel.pictureRect.height)
        readonly property ShaderEffectSource picture: root.carousel.picture

        visible: root.carousel.cutsItems
        x: -clipped.margin
        y: -clipped.margin
        width: root.width + 2 * clipped.margin
        height: root.height + 2 * clipped.margin
        fragmentShader: "qrc:/qt/qml/Material3/carousel/carouselitem.frag.qsb"
    }
}
