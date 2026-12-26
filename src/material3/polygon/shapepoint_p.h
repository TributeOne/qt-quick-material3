// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Point, the engine's Offset with the extension
// PointGeometry (shapes/point.dart), and from the Flutter engine 3.47.9
// (https://github.com/flutter/flutter): the arithmetic of Offset
// (engine/src/flutter/lib/ui/geometry.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

// The arithmetic below is inline, so every file that includes this has a copy of it: none
// of them may fuse a multiplication and an addition (cubicbezier.cpp). Said here too, so
// that it holds whoever includes this and whatever stands above the include.
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include <QtCore/QPointF>

#include <cmath>

namespace Material3 {

// A point of the shapes' arithmetic, and nothing outside this part: the source's Point with
// what it computes, operation by operation. Only the files of this part that are compiled
// without fused operations include it (part.cmake, NO_FP_CONTRACT_SOURCES), below their
// pragma: its arithmetic is theirs.
struct ShapePoint
{
    double x = 0.0;
    double y = 0.0;

    constexpr ShapePoint() = default;
    constexpr ShapePoint(double x, double y)
        : x(x)
        , y(y)
    {
    }
    explicit ShapePoint(QPointF point)
        : x(point.x())
        , y(point.y())
    {
    }

    QPointF toPointF() const { return { x, y }; }

    // The operators of Offset (geometry.dart:205-258)
    friend ShapePoint operator-(ShapePoint a, ShapePoint b) { return { a.x - b.x, a.y - b.y }; }
    friend ShapePoint operator+(ShapePoint a, ShapePoint b) { return { a.x + b.x, a.y + b.y }; }
    friend ShapePoint operator*(ShapePoint a, double operand)
    {
        return { a.x * operand, a.y * operand };
    }
    friend ShapePoint operator/(ShapePoint a, double operand)
    {
        return { a.x / operand, a.y / operand };
    }

    // geometry.dart:143, 148, 177
    double distance() const { return std::sqrt(x * x + y * y); }
    double distanceSquared() const { return x * x + y * y; }
    double direction() const { return std::atan2(y, x); }

    // shapes/point.dart:38, 50, 58, 61-65
    ShapePoint rotate90() const { return { -y, x }; }
    double dotProduct(ShapePoint other) const { return x * other.x + y * other.y; }
    bool turnsClockwiseTo(ShapePoint other) const { return (x * other.y - y * other.x) > 0; }
    ShapePoint unitVector() const { return *this / distance(); }
};

} // namespace Material3
