// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the values below are the corner radii its
// components' defaults are generated with (generated/*_defaults_m3.g.dart). The source has
// no class that names them; the grouping and the names, those of the Material 3 shape
// scale, are this project's.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton Shapes: the corner radii of the shape scale, in logical pixels.
//
//     Rectangle { radius: Shapes.medium }
//
// Each value is cited with one line of the source that is generated from the token; the
// source writes the number out wherever a component uses it. C++ code reads the same
// constants: Material3::Shapes::medium.
//
// The values that end in Top, Start or End round two corners only and leave the others
// square. They are the radius of the rounded corners; which corners is said here, not in
// the value. Since Qt 6.7 a Rectangle has a radius per corner:
//
//     Rectangle {
//         topLeftRadius: Shapes.extraLargeTop
//         topRightRadius: Shapes.extraLargeTop
//     }
//
// Start and end follow the layout direction: start is the left side from left to right.
class Shapes : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal none MEMBER none CONSTANT FINAL)
    Q_PROPERTY(qreal extraSmall MEMBER extraSmall CONSTANT FINAL)
    Q_PROPERTY(qreal small MEMBER small CONSTANT FINAL)
    Q_PROPERTY(qreal medium MEMBER medium CONSTANT FINAL)
    Q_PROPERTY(qreal large MEMBER large CONSTANT FINAL)
    Q_PROPERTY(qreal extraLarge MEMBER extraLarge CONSTANT FINAL)
    Q_PROPERTY(qreal full MEMBER full CONSTANT FINAL)
    Q_PROPERTY(qreal extraSmallTop MEMBER extraSmallTop CONSTANT FINAL)
    Q_PROPERTY(qreal extraLargeTop MEMBER extraLargeTop CONSTANT FINAL)
    Q_PROPERTY(qreal largeStart MEMBER largeStart CONSTANT FINAL)
    Q_PROPERTY(qreal largeEnd MEMBER largeEnd CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // A RoundedRectangleBorder without a radius (list_tile_defaults_m3.g.dart:16)
    static constexpr qreal none = 0.0;
    static constexpr qreal extraSmall = 4.0; // menu_defaults_m3.g.dart:19
    static constexpr qreal small = 8.0; // chip_defaults_m3.g.dart:14
    static constexpr qreal medium = 12.0; // card_defaults_m3.g.dart:28
    static constexpr qreal large = 16.0; // fab_defaults_m3.g.dart:47
    static constexpr qreal extraLarge = 28.0; // dialog_defaults_m3.g.dart:15

    // Fully rounded ends. The source has no number for it: the token becomes a
    // StadiumBorder (filled_button_defaults_m3.g.dart:122), whose radius is half of the
    // shorter side of whatever it surrounds (flutter: painting/stadium_border.dart:87).
    // Here it is a radius larger than any item: a Rectangle draws no radius beyond half of
    // its shorter side, which makes this value a stadium. The number itself means nothing.
    static constexpr qreal full = 1000000.0;

    // The two top corners. The default of the source's UnderlineInputBorder, the border of
    // a filled text field (input_border.dart:155-158).
    static constexpr qreal extraSmallTop = 4.0;
    // The two top corners (bottom_sheet_defaults_m3.g.dart:16)
    static constexpr qreal extraLargeTop = 28.0;
    // The two corners of the start side (drawer_defaults_m3.g.dart:40)
    static constexpr qreal largeStart = 16.0;
    // The two corners of the end side (drawer_defaults_m3.g.dart:32)
    static constexpr qreal largeEnd = 16.0;
};

} // namespace Material3
