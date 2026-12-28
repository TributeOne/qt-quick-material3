// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the data of its animated icons is made of
// (animated_icons/animated_icons.dart, animated_icons/animated_icons_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QPointF>
#include <QtCore/QSizeF>
#include <QtCore/QSpan>

namespace Material3 {

// The data of an animated icon as numbers, for the files of this part. Every list of numbers
// has the values of one thing at moments equally spaced in time (animated_icons.dart:286-296);
// a list of one value stands still. The source keeps a list of commands for a path; in all of
// its icons that list is one contour after the other, each a move, cubic curves and a close,
// and so it is kept here.

// _PathCubicTo (animated_icons.dart:241-262)
struct AnimatedIconCurve
{
    QSpan<const QPointF> control0;
    QSpan<const QPointF> control1;
    QSpan<const QPointF> target;
};

// _PathMoveTo (animated_icons.dart:229-239), the curves and _PathClose (:277-284)
struct AnimatedIconContour
{
    QSpan<const QPointF> start;
    QSpan<const AnimatedIconCurve> curves;
};

// _PathFrames (animated_icons.dart:196-213)
struct AnimatedIconPath
{
    QSpan<const double> opacities;
    QSpan<const AnimatedIconContour> contours;
};

// _AnimatedIconData (animated_icons_data.dart:129-137)
struct AnimatedIconData
{
    QSizeF size;
    QSpan<const AnimatedIconPath> paths;
    bool matchTextDirection = false;
};

// The icons in the order of AnimatedIcons::Icon (animatedicondata.cpp, which is generated)
QSpan<const AnimatedIconData> animatedIconData();

} // namespace Material3
