// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its CubicBezier (shapes/cubic.dart), with the
// constants and the small functions of shapes/utils.dart. That library is itself a port of
// the AndroidX library graphics-shapes (The Android Open Source Project, Apache License 2.0),
// as its files say.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: C is shapes/cubic.dart, U is shapes/utils.dart.

#pragma once

#include <QtCore/QList>
#include <QtCore/QPointF>

#include <functional>

namespace Material3 {

// The source's ShapePointTransformer (shapes/point.dart:21): where a point of a shape goes
using ShapePointTransformer = std::function<QPointF(double x, double y)>;

// A rectangle by its four edges, as the source's Rect.fromLTRB keeps one: the bounds of a
// curve or a shape. Its right edge is not a left edge plus a width, so it is the number the
// source has.
struct ShapeBounds
{
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;

    double width() const;
    double height() const;
    // left + width / 2, top + height / 2 (flutter 3.47.9:
    // engine/src/flutter/lib/ui/geometry.dart:844)
    QPointF center() const;
    // left >= right || top >= bottom (the same file:745)
    bool isEmpty() const;
    // The smallest rectangle around both (the same file:792-799)
    ShapeBounds expandedToInclude(const ShapeBounds &other) const;

    friend bool operator==(const ShapeBounds &a, const ShapeBounds &b)
    {
        return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
    }
};

// A cubic Bézier curve: the source's CubicBezier (C:23-416), from anchor0 to anchor1 with the
// control points control0 and control1. A value, in doubles as the source's.
//
// Every expression of this part is the source's, in doubles and in its order, without fused
// operations, so that a shape here is the original's to the last digits
// (tests/auto/polygon/tst_roundedpolygon.cpp says how near).
struct CubicBezier
{
    double anchor0X = 0.0;
    double anchor0Y = 0.0;
    double control0X = 0.0;
    double control0Y = 0.0;
    double control1X = 0.0;
    double control1Y = 0.0;
    double anchor1X = 0.0;
    double anchor1Y = 0.0;

    // C:26-36
    static CubicBezier fromPoints(QPointF anchor0, QPointF control0, QPointF control1,
                                  QPointF anchor1);
    // A straight line as a curve, with its control points at the thirds (C:55-66)
    static CubicBezier straightLine(QPointF p0, QPointF p1);
    // The arc of a circle around center from p0 to p1, which are on it; a straight line when
    // the two are nearly the same point (C:74-107)
    static CubicBezier circularArc(QPointF center, QPointF p0, QPointF p1);
    // A curve of no length at a point (C:113-114)
    static CubicBezier point(QPointF point);

    QPointF anchor0() const { return { anchor0X, anchor0Y }; }
    QPointF control0() const { return { control0X, control0Y }; }
    QPointF control1() const { return { control1X, control1Y }; }
    QPointF anchor1() const { return { anchor1X, anchor1Y }; }

    // The point at t of 0..1 (C:154-172)
    QPointF pointAt(double t) const;
    double pointAtX(double t) const;
    double pointAtY(double t) const;

    // Whether the two anchors are nearer than distanceEpsilon on both axes (C:180-182)
    bool isZeroLength() const;
    // Whether the way over the end of this curve to the end of the next turns clockwise
    // (C:186)
    bool convexTo(const CubicBezier &next) const;

    // The exact bounds, and those of the anchors and the control points, which are faster and
    // may be larger (C:195-324)
    ShapeBounds calculateBounds() const;
    ShapeBounds calculateApproximateBounds() const;

    // The two curves this one is made of, before t and after it (C:328-354)
    std::pair<CubicBezier, CubicBezier> split(double t) const;
    // The same curve from its end to its start (C:358-367)
    CubicBezier reversed() const;
    // C:371-377
    CubicBezier transformed(const ShapePointTransformer &transformer) const;

    friend bool operator==(const CubicBezier &a, const CubicBezier &b)
    {
        return a.anchor0X == b.anchor0X && a.anchor0Y == b.anchor0Y
                && a.control0X == b.control0X && a.control0Y == b.control0Y
                && a.control1X == b.control1X && a.control1Y == b.control1Y
                && a.anchor1X == b.anchor1X && a.anchor1Y == b.anchor1Y;
    }
};

namespace ShapeMath {

// When two points are the same, and two angles, within what rounding leaves (U:16, 19), and
// the wider one for what an eye takes as the same (U:26)
inline constexpr double distanceEpsilon = 1e-5;
inline constexpr double angleEpsilon = 1e-6;
inline constexpr double relaxedDistanceEpsilon = 5e-3;

// start * (1 - fraction) + stop * fraction (U:42-44)
double lerp(double start, double stop, double fraction);
// Dart's % of two doubles, which is never negative for a positive divisor, twice: U:67
double positiveModulo(double number, double modulus);
// Dart's % itself: the remainder with the sign of the divisor's size, 0.0 and not -0.0
double dartModulo(double number, double modulus);
// dart:math's min and max of two doubles, with their zeros and their NaN
double dartMin(double a, double b);
double dartMax(double a, double b);
// flutter 3.47.9: engine/src/flutter/lib/ui/math.dart:13-25
double clampDouble(double x, double min, double max);
// dart:math's sin and cos: those of the C library, each called by itself. Where the two of
// one angle stand side by side, an optimizing compiler asks the library for both at once
// (Clang on macOS, from -O1 on), and that answer differs from the two single ones in the
// last digit. Every sine and cosine of a shape goes through these.
double sine(double radians);
double cosine(double radians);

} // namespace ShapeMath

} // namespace Material3
