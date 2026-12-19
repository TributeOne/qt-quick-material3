// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its curve
// ThreePointCubic and the constant Curves.easeInOutCubicEmphasized (animation/curves.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "easings.h"

#include <QtCore/QPointF>

namespace Material3 {

// Two cubic curves that meet in a point: the framework's ThreePointCubic (flutter:
// animation/curves.dart:453-528). Each half is a Cubic of its own, scaled into its part of
// the square, and evaluated as the source evaluates it.
struct ThreePointCubic
{
    QPointF a1;
    QPointF b1;
    QPointF midpoint;
    QPointF a2;
    QPointF b2;

    // The value at t; 0 and 1 are themselves (flutter: animation/curves.dart:93-95)
    double transform(double t) const;
};

// The framework's curves that C++ code of several parts evaluates, with the names of the
// framework's class Curves. Not for QML: a three-point curve is no list of a Bezier spline
// easing that Qt evaluates the source's way.
struct Curves
{
    // Curves.easeInOutCubicEmphasized (flutter: animation/curves.dart:1781-1787). The path of
    // mdc-android's motionEasingEmphasizedInterpolator is the same curve
    // (mdc-android: lib/java/com/google/android/material/motion/res/values/tokens.xml:55);
    // where both have it, the pinned source's evaluation is the one taken
    // (docs/decisions/0025).
    static constexpr ThreePointCubic easeInOutCubicEmphasized {
        { 0.05, 0.0 }, { 0.133333, 0.06 }, { 0.166666, 0.4 }, { 0.208333, 0.82 }, { 0.25, 1.0 }
    };
};

} // namespace Material3
