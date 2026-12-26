// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see cubicbezier.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: C is shapes/cubic.dart, U is shapes/utils.dart.

// No multiplication and addition of this file may become one fused operation: the source
// runs on the Dart VM, which rounds after each operation, and the shapes are compared with
// its numbers digit by digit. The part names this file as NO_FP_CONTRACT_SOURCES; the pragmas
// say the same for another build (src/material3/spring/springsimulation.cpp tells the whole
// of it).
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "cubicbezier.h"

#include "shapepoint_p.h"

#include <cmath>

namespace Material3 {

using namespace ShapeMath;

double ShapeBounds::width() const
{
    return right - left;
}

double ShapeBounds::height() const
{
    return bottom - top;
}

QPointF ShapeBounds::center() const
{
    return { left + width() / 2.0, top + height() / 2.0 };
}

bool ShapeBounds::isEmpty() const
{
    return left >= right || top >= bottom;
}

ShapeBounds ShapeBounds::expandedToInclude(const ShapeBounds &other) const
{
    return { dartMin(left, other.left), dartMin(top, other.top), dartMax(right, other.right),
             dartMax(bottom, other.bottom) };
}

namespace ShapeMath {

double lerp(double start, double stop, double fraction)
{
    return start * (1 - fraction) + stop * fraction;
}

double dartModulo(double number, double modulus)
{
    // The VM's Double_modulo: the C library's fmod, 0.0 for either zero, and the divisor's
    // size added to a negative remainder
    double remainder = std::fmod(number, modulus);
    if (remainder == 0.0)
        remainder = 0.0;
    else if (remainder < 0.0)
        remainder = modulus < 0.0 ? remainder - modulus : remainder + modulus;
    return remainder;
}

double positiveModulo(double number, double modulus)
{
    return dartModulo(dartModulo(number, modulus) + modulus, modulus);
}

double dartMin(double a, double b)
{
    if (a > b)
        return b;
    if (a < b)
        return a;
    // -0.0 if either is, and not a number if b is not one
    if (a == 0.0)
        return (a + b) * a * b;
    if (std::isnan(b))
        return b;
    return a;
}

double dartMax(double a, double b)
{
    if (a > b)
        return a;
    if (a < b)
        return b;
    // 0.0 if either is, and not a number if b is not one
    if (a == 0.0)
        return a + b;
    if (std::isnan(b))
        return b;
    return a;
}

double clampDouble(double x, double min, double max)
{
    if (x < min)
        return min;
    if (x > max)
        return max;
    if (std::isnan(x))
        return max;
    return x;
}

// Not inlined, so that no caller has the two of one angle side by side (cubicbezier.h). Qt
// has a macro for that and none that also keeps an optimizer which looks across functions
// from learning what they do (GCC's noipa): a build with GCC and link-time optimization was
// not looked at.
Q_NEVER_INLINE double sine(double radians)
{
    return std::sin(radians);
}

Q_NEVER_INLINE double cosine(double radians)
{
    return std::cos(radians);
}

} // namespace ShapeMath

CubicBezier CubicBezier::fromPoints(QPointF anchor0, QPointF control0, QPointF control1,
                                    QPointF anchor1)
{
    return { anchor0.x(),  anchor0.y(),  control0.x(), control0.y(),
             control1.x(), control1.y(), anchor1.x(),  anchor1.y() };
}

CubicBezier CubicBezier::straightLine(QPointF p0, QPointF p1)
{
    // C:56-65. The thirds are 1 / 3 and 2 / 3 in doubles.
    return { p0.x(),
             p0.y(),
             lerp(p0.x(), p1.x(), 1.0 / 3),
             lerp(p0.y(), p1.y(), 1.0 / 3),
             lerp(p0.x(), p1.x(), 2.0 / 3),
             lerp(p0.y(), p1.y(), 2.0 / 3),
             p1.x(),
             p1.y() };
}

CubicBezier CubicBezier::circularArc(QPointF centerPoint, QPointF point0, QPointF point1)
{
    const ShapePoint center(centerPoint);
    const ShapePoint p0(point0);
    const ShapePoint p1(point1);
    const ShapePoint p0FromCenter = p0 - center; // C:75
    const ShapePoint p1FromCenter = p1 - center;
    const ShapePoint p0d = p0FromCenter.unitVector();
    const ShapePoint p1d = p1FromCenter.unitVector();
    const ShapePoint rotatedP0 = p0d.rotate90();
    const ShapePoint rotatedP1 = p1d.rotate90();
    const bool clockwise = rotatedP0.dotProduct(p1FromCenter) >= 0; // C:81
    const double cosa = p0d.dotProduct(p1d);

    // p0 ~= p1 (C:85-87)
    if (cosa > 0.999)
        return straightLine(point0, point1);

    // C:89-95, from the left to the right as the source's operators bind
    const double k = p0FromCenter.distance() * 4 / 3
            * (std::sqrt(2 * (1 - cosa)) - std::sqrt(1 - cosa * cosa)) / (1 - cosa)
            * (clockwise ? 1 : -1);

    return { p0.x,
             p0.y,
             p0.x + rotatedP0.x * k,
             p0.y + rotatedP0.y * k,
             p1.x - rotatedP1.x * k,
             p1.y - rotatedP1.y * k,
             p1.x,
             p1.y }; // C:97-106
}

CubicBezier CubicBezier::point(QPointF point)
{
    return { point.x(), point.y(), point.x(), point.y(),
             point.x(), point.y(), point.x(), point.y() };
}

QPointF CubicBezier::pointAt(double t) const
{
    return { pointAtX(t), pointAtY(t) };
}

double CubicBezier::pointAtX(double t) const
{
    const double u = 1 - t; // C:158-162
    return anchor0X * (u * u * u) + control0X * (3 * t * u * u) + control1X * (3 * t * t * u)
            + anchor1X * (t * t * t);
}

double CubicBezier::pointAtY(double t) const
{
    const double u = 1 - t; // C:167-171
    return anchor0Y * (u * u * u) + control0Y * (3 * t * u * u) + control1Y * (3 * t * t * u)
            + anchor1Y * (t * t * t);
}

bool CubicBezier::isZeroLength() const
{
    return std::abs(anchor0X - anchor1X) < distanceEpsilon
            && std::abs(anchor0Y - anchor1Y) < distanceEpsilon;
}

bool CubicBezier::convexTo(const CubicBezier &next) const
{
    // convex(anchor0, anchor1, next.anchor1) (C:186, U:94-96)
    const ShapePoint previous(anchor0X, anchor0Y);
    const ShapePoint current(anchor1X, anchor1Y);
    const ShapePoint following(next.anchor1X, next.anchor1Y);
    return (current - previous).turnsClockwiseTo(following - current);
}

namespace {

bool zeroIsh(double value) // C:188
{
    return std::abs(value) < distanceEpsilon;
}

// The smallest and the largest of one coordinate of a curve, begun with those of its anchors:
// the roots of the derivative, a quadratic (C:227-274 for x, 277-321 for y)
template<typename PointAt>
void extremes(double anchor0, double control0, double control1, double anchor1, double &min,
              double &max, PointAt pointAt)
{
    const auto include = [&min, &max, &pointAt](double t) {
        if (t >= 0 && t <= 1) {
            const double value = pointAt(t);
            if (value < min)
                min = value;
            if (value > max)
                max = value;
        }
    };

    const double a = -anchor0 + 3 * control0 - 3 * control1 + anchor1;
    const double b = 2 * anchor0 - 4 * control0 + 2 * control1;
    const double c = -anchor0 + control0;

    if (zeroIsh(a)) {
        // Muller's method, which finds the one root when a is 0 (C:234-246)
        if (b != 0)
            include(2 * c / (-2 * b));
    } else {
        const double s = b * b - 4 * a * c;
        if (s >= 0) {
            const double root = std::sqrt(s);
            include((-b + root) / (2 * a));
            include((-b - root) / (2 * a));
        }
    }
}

} // namespace

ShapeBounds CubicBezier::calculateBounds() const
{
    // of no length: the point itself (C:207-209)
    if (isZeroLength())
        return { anchor0X, anchor0Y, anchor0X, anchor0Y };

    double minX = dartMin(anchor0X, anchor1X); // C:211-214
    double minY = dartMin(anchor0Y, anchor1Y);
    double maxX = dartMax(anchor0X, anchor1X);
    double maxY = dartMax(anchor0Y, anchor1Y);

    extremes(anchor0X, control0X, control1X, anchor1X, minX, maxX,
             [this](double t) { return pointAtX(t); });
    extremes(anchor0Y, control0Y, control1Y, anchor1Y, minY, maxY,
             [this](double t) { return pointAtY(t); });

    return { minX, minY, maxX, maxY };
}

ShapeBounds CubicBezier::calculateApproximateBounds() const
{
    if (isZeroLength())
        return { anchor0X, anchor0Y, anchor0X, anchor0Y };

    const double minX = dartMin(anchor0X, anchor1X);
    const double minY = dartMin(anchor0Y, anchor1Y);
    const double maxX = dartMax(anchor0X, anchor1X);
    const double maxY = dartMax(anchor0Y, anchor1Y);

    // the box of the anchors and the control points (C:216-225)
    return { dartMin(minX, dartMin(control0X, control1X)),
             dartMin(minY, dartMin(control0Y, control1Y)),
             dartMax(maxX, dartMax(control0X, control1X)),
             dartMax(maxY, dartMax(control0Y, control1Y)) };
}

std::pair<CubicBezier, CubicBezier> CubicBezier::split(double t) const
{
    const double u = 1 - t; // C:329-353
    const double pointX = pointAtX(t);
    const double pointY = pointAtY(t);

    return { CubicBezier { anchor0X, anchor0Y, anchor0X * u + control0X * t,
                           anchor0Y * u + control0Y * t,
                           anchor0X * (u * u) + control0X * (2 * u * t) + control1X * (t * t),
                           anchor0Y * (u * u) + control0Y * (2 * u * t) + control1Y * (t * t),
                           pointX, pointY },
             CubicBezier { pointX, pointY,
                           control0X * (u * u) + control1X * (2 * u * t) + anchor1X * (t * t),
                           control0Y * (u * u) + control1Y * (2 * u * t) + anchor1Y * (t * t),
                           control1X * u + anchor1X * t, control1Y * u + anchor1Y * t, anchor1X,
                           anchor1Y } };
}

CubicBezier CubicBezier::reversed() const
{
    return { anchor1X,  anchor1Y,  control1X, control1Y,
             control0X, control0Y, anchor0X,  anchor0Y };
}

CubicBezier CubicBezier::transformed(const ShapePointTransformer &transformer) const
{
    // one after the other, in the source's order (C:372-375): a transformer may count
    const QPointF anchor0 = transformer(anchor0X, anchor0Y);
    const QPointF control0 = transformer(control0X, control0Y);
    const QPointF control1 = transformer(control1X, control1Y);
    const QPointF anchor1 = transformer(anchor1X, anchor1Y);
    return fromPoints(anchor0, control0, control1, anchor1);
}

} // namespace Material3
