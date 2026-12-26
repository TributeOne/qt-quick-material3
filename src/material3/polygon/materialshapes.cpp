// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see materialshapes.h, with the two operations of the
// package vector_math 2.4.4 of the same repository by which the source turns and scales some
// of the shapes (lib/src/vector_math_64/matrix4.dart:923-942, 965-982).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line without a file name is one of material_shapes.dart.

// No fused operations, as in cubicbezier.cpp
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "materialshapes.h"

#include "shapepoint_p.h"

#include <QtCore/qlogging.h>

#include <array>
#include <cmath>
#include <initializer_list>
#include <mutex>

namespace Material3 {

using namespace ShapeMath;

namespace {

constexpr double pi = 3.1415926535897932; // dart:math's pi

constexpr CornerRounding cornerRound15 { 0.15, 0.0 }; // :40-44
constexpr CornerRounding cornerRound20 { 0.2, 0.0 };
constexpr CornerRounding cornerRound30 { 0.3, 0.0 };
constexpr CornerRounding cornerRound50 { 0.5, 0.0 };
constexpr CornerRounding cornerRound100 { 1.0, 0.0 };

constexpr double negative45Radians = -45 * pi / 180; // :46-48
constexpr double negative90Radians = -90 * pi / 180;
constexpr double negative135Radians = -135 * pi / 180;

// The four numbers of the source's Matrix4 that move a point of the plane, and its place:
// what Matrix4.identity() with rotateZ() and scale() gives to asPointTransformer()
// (shapes/point.dart:92-95)
struct PlaneMatrix
{
    double m0 = 1.0;
    double m1 = 0.0;
    double m4 = 0.0;
    double m5 = 1.0;
    double m12 = 0.0;
    double m13 = 0.0;

    // vector_math 2.4.4: lib/src/vector_math_64/matrix4.dart:923-942
    PlaneMatrix &rotateZ(double angle)
    {
        const double cosAngle = cosine(angle);
        const double sinAngle = sine(angle);
        const double t1 = m0 * cosAngle + m4 * sinAngle;
        const double t2 = m1 * cosAngle + m5 * sinAngle;
        const double t5 = m0 * -sinAngle + m4 * cosAngle;
        const double t6 = m1 * -sinAngle + m5 * cosAngle;
        m0 = t1;
        m1 = t2;
        m4 = t5;
        m5 = t6;
        return *this;
    }

    // vector_math 2.4.4: lib/src/vector_math_64/matrix4.dart:965-982
    PlaneMatrix &scale(double sx, double sy)
    {
        m0 *= sx;
        m1 *= sx;
        m4 *= sy;
        m5 *= sy;
        return *this;
    }

    ShapePointTransformer asPointTransformer() const
    {
        const PlaneMatrix m = *this;
        return [m](double x, double y) {
            return QPointF(m.m0 * x + m.m4 * y + m.m12, m.m1 * x + m.m5 * y + m.m13);
        };
    }
};

// A vertex with its rounding: the source's _PointNRound (:475-481)
struct PointNRound
{
    constexpr PointNRound(double x, double y, CornerRounding r = {})
        : p(x, y)
        , r(r)
    {
    }

    ShapePoint p;
    CornerRounding r;
};

// shapes/point.dart:41-47
ShapePoint rotate(ShapePoint point, double degrees, ShapePoint center)
{
    const double radians = degrees * pi / 180;
    const ShapePoint off = point - center;
    const double cos = cosine(radians);
    const double sin = sine(radians);
    return ShapePoint(off.x * cos - off.y * sin, off.x * sin + off.y * cos) + center;
}

// The vertices repeated around the center, reps times, each time turned on or, with
// mirroring, each second time mirrored (:429-472)
QList<PointNRound> doRepeat(const QList<PointNRound> &points, int reps, ShapePoint center,
                            bool mirroring)
{
    QList<PointNRound> result;
    const int np = int(points.size());

    if (mirroring) {
        struct Measure
        {
            double angle;
            double distance;
        };
        QList<Measure> measures; // :438-442
        measures.reserve(np);
        for (const PointNRound &point : points) {
            const ShapePoint off = point.p - center;
            measures.append({ off.direction(), off.distance() });
        }
        const int actualReps = reps * 2;
        const double sectionAngle = pi * 2 / actualReps;

        for (int r = 0; r < actualReps; ++r) { // :446-461
            const bool isEven = r % 2 == 0;
            for (int index = 0; index < np; ++index) {
                const int i = isEven ? index : np - 1 - index;
                if (i > 0 || isEven) {
                    const double a = sectionAngle * r
                            + (isEven ? measures[i].angle
                                      : sectionAngle - measures[i].angle + 2 * measures[0].angle);
                    const ShapePoint finalPoint
                            = ShapePoint(cosine(a), sine(a)) * measures[i].distance + center;
                    result.append(PointNRound(finalPoint.x, finalPoint.y, points[i].r));
                }
            }
        }
    } else {
        for (int i = 0; i < np * reps; ++i) { // :464-468
            const double degrees = double((i / np) * 360) / reps;
            const ShapePoint point = rotate(points[i % np].p, degrees, center);
            result.append(PointNRound(point.x, point.y, points[i % np].r));
        }
    }

    return result;
}

// :414-427
RoundedPolygon customPolygon(std::initializer_list<PointNRound> pnr, int reps,
                             bool mirroring = false)
{
    const ShapePoint center(0.5, 0.5);
    const QList<PointNRound> actualPoints = doRepeat(pnr, reps, center, mirroring);
    QList<QPointF> vertices;
    QList<CornerRounding> rounding;
    vertices.reserve(actualPoints.size());
    rounding.reserve(actualPoints.size());
    for (const PointNRound &point : actualPoints) {
        vertices.append(point.p.toPointF());
        rounding.append(point.r);
    }
    return RoundedPolygon::fromVertices(vertices, {}, rounding, center.toPointF());
}

constexpr bool mirrored = true;

RoundedPolygon make(MaterialShapes::Shape shape)
{
    switch (shape) {
    case MaterialShapes::Circle: // :51-55
        return RoundedPolygon::circle(10, 0.5, { 0.5, 0.5 });
    case MaterialShapes::Square: // :58-63
        return RoundedPolygon::rectangle(1, 1, cornerRound30, {}, { 0.5, 0.5 });
    case MaterialShapes::Slanted: // :66-69
        return customPolygon({ { 0.926, 0.970, { 0.189, 0.811 } },
                               { -0.021, 0.967, { 0.187, 0.057 } } },
                             2)
                .normalized();
    case MaterialShapes::Arch: // :72-83
        return RoundedPolygon(4, 1.0, {}, {},
                              { cornerRound100, cornerRound100, cornerRound20, cornerRound20 })
                .transformed(PlaneMatrix().rotateZ(negative135Radians).asPointTransformer())
                .normalized();
    case MaterialShapes::SemiCircle: // :86-90
        return RoundedPolygon::rectangle(
                       1.6, 1, {},
                       { cornerRound20, cornerRound20, cornerRound100, cornerRound100 })
                .normalized();
    case MaterialShapes::Oval: // :93-100
        return RoundedPolygon::circle()
                .transformed(PlaneMatrix()
                                     .rotateZ(negative45Radians)
                                     .scale(1.0, 0.64)
                                     .asPointTransformer())
                .normalized();
    case MaterialShapes::Pill: // :103-111
        return customPolygon({ { 0.961, 0.039, { 0.426 } }, { 1.001, 0.428 }, { 1, 0.609, { 1 } } },
                             2, mirrored)
                .normalized();
    case MaterialShapes::Triangle: // :114-116
        return RoundedPolygon(3, 1.0, {}, cornerRound20)
                .transformed(PlaneMatrix().rotateZ(negative90Radians).asPointTransformer())
                .normalized();
    case MaterialShapes::Arrow: // :119-124
        return customPolygon({ { 0.5, 0.892, { 0.313 } },
                               { -0.216, 1.05, { 0.207 } },
                               { 0.499, -0.16, { 0.215, 1 } },
                               { 1.225, 1.06, { 0.211 } } },
                             1)
                .normalized();
    case MaterialShapes::Fan: // :127-132
        return customPolygon({ { 1.004, 1, { 0.148, 0.417 } },
                               { 0, 1, { 0.151 } },
                               { 0, -0.003, { 0.148 } },
                               { 0.978, 0.02, { 0.803 } } },
                             1)
                .normalized();
    case MaterialShapes::Diamond: // :135-138
        return customPolygon({ { 0.5, 1.096, { 0.151, 0.524 } }, { 0.04, 0.5, { .159 } } }, 2)
                .normalized();
    case MaterialShapes::ClamShell: // :141-145
        return customPolygon({ { 0.171, 0.841, { 0.159 } },
                               { -0.02, 0.5, { 0.140 } },
                               { 0.17, 0.159, { 0.159 } } },
                             2)
                .normalized();
    case MaterialShapes::Pentagon: // :148-156
        return customPolygon({ { 0.5, -0.009, { 0.172 } },
                               { 1.03, 0.365, { 0.164 } },
                               { 0.828, 0.97, { 0.169 } } },
                             1, mirrored)
                .normalized();
    case MaterialShapes::Gem: // :159-168
        return customPolygon({ { 0.499, 1.023, { 0.241, 0.778 } },
                               { -0.005, 0.792, { 0.208 } },
                               { 0.073, 0.258, { 0.228 } },
                               { 0.433, 0.0, { 0.491 } } },
                             1, mirrored)
                .normalized();
    case MaterialShapes::Sunny: // :171-175
        return RoundedPolygon::star(8, 1.0, 0.8, cornerRound15).normalized();
    case MaterialShapes::VerySunny: // :178-181
        return customPolygon({ { 0.5, 1.080, { 0.085 } }, { 0.358, 0.843, { 0.085 } } }, 8)
                .normalized();
    case MaterialShapes::Cookie4Sided: // :184-187
        return customPolygon({ { 1.237, 1.236, { 0.258 } }, { 0.5, 0.918, { 0.233 } } }, 4)
                .normalized();
    case MaterialShapes::Cookie6Sided: // :190-193
        return customPolygon({ { 0.723, 0.884, { 0.394 } }, { 0.5, 1.099, { 0.398 } } }, 6)
                .normalized();
    case MaterialShapes::Cookie7Sided: // :196-199
        return RoundedPolygon::star(7, 1.0, 0.75, cornerRound50)
                .transformed(PlaneMatrix().rotateZ(negative90Radians).asPointTransformer())
                .normalized();
    case MaterialShapes::Cookie9Sided: // :202-205
        return RoundedPolygon::star(9, 1.0, 0.8, cornerRound50)
                .transformed(PlaneMatrix().rotateZ(negative90Radians).asPointTransformer())
                .normalized();
    case MaterialShapes::Cookie12Sided: // :208-211
        return RoundedPolygon::star(12, 1.0, 0.8, cornerRound50)
                .transformed(PlaneMatrix().rotateZ(negative90Radians).asPointTransformer())
                .normalized();
    case MaterialShapes::Clover4Leaf: // :214-221
        return customPolygon({ { 0.5, 0.074 }, { 0.725, -0.099, { 0.476 } } }, 4, mirrored)
                .normalized();
    case MaterialShapes::Clover8Leaf: // :224-227
        return customPolygon({ { 0.5, 0.036 }, { 0.758, -0.101, { 0.209 } } }, 8).normalized();
    case MaterialShapes::Burst: // :230-233
        return customPolygon({ { 0.5, -0.006, { 0.006 } }, { 0.592, 0.158, { 0.006 } } }, 12)
                .normalized();
    case MaterialShapes::SoftBurst: // :236-239
        return customPolygon({ { 0.193, 0.277, { 0.053 } }, { 0.176, 0.055, { 0.053 } } }, 10)
                .normalized();
    case MaterialShapes::Boom: // :242-245
        return customPolygon({ { 0.457, 0.296, { 0.007 } }, { 0.5, -0.051, { 0.007 } } }, 15)
                .normalized();
    case MaterialShapes::SoftBoom: // :248-257
        return customPolygon({ { 0.733, 0.454 },
                               { 0.839, 0.437, { 0.532 } },
                               { 0.949, 0.449, { 0.439, 1 } },
                               { 0.998, 0.478, { 0.174 } } },
                             16, mirrored)
                .normalized();
    case MaterialShapes::Flower: // :260-268
        return customPolygon({ { 0.370, 0.187 },
                               { 0.416, 0.049, { 0.381 } },
                               { 0.479, 0.001, { 0.095 } } },
                             8, mirrored)
                .normalized();
    case MaterialShapes::Puffy: // :271-287
        return customPolygon({ { 0.5, 0.053 },
                               { 0.545, -0.04, { 0.405 } },
                               { 0.670, -0.035, { 0.426 } },
                               { 0.717, 0.066, { 0.574 } },
                               { 0.722, 0.128 },
                               { 0.777, 0.002, { 0.36 } },
                               { 0.914, 0.149, { 0.66 } },
                               { 0.926, 0.289, { 0.66 } },
                               { 0.881, 0.346 },
                               { 0.940, 0.344, { 0.126 } },
                               { 1.003, 0.437, { 0.255 } } },
                             2, mirrored)
                .transformed(PlaneMatrix().scale(1.0, 0.742).asPointTransformer())
                .normalized();
    case MaterialShapes::PuffyDiamond: // :290-298
        return customPolygon({ { 0.87, 0.13, { 0.146 } },
                               { 0.818, 0.357 },
                               { 1, 0.332, { 0.853 } } },
                             4, mirrored)
                .normalized();
    case MaterialShapes::Ghostish: // :301-310
        return customPolygon({ { 0.5, 0, { 1 } },
                               { 1, 0, { 1 } },
                               { 1, 1.14, { 0.254, 0.106 } },
                               { 0.575, 0.906, { 0.253 } } },
                             1, mirrored)
                .normalized();
    case MaterialShapes::PixelCircle: // :313-326
        return customPolygon({ { 0.5, 0 },
                               { 0.704, 0 },
                               { 0.704, 0.065 },
                               { 0.843, 0.065 },
                               { 0.843, 0.148 },
                               { 0.926, 0.148 },
                               { 0.926, 0.296 },
                               { 1, 0.296 } },
                             2, mirrored)
                .normalized();
    case MaterialShapes::PixelTriangle: // :329-347
        return customPolygon({ { 0.11, 0.5 },
                               { 0.113, 0 },
                               { 0.287, 0 },
                               { 0.287, 0.087 },
                               { 0.421, 0.087 },
                               { 0.421, 0.17 },
                               { 0.56, 0.17 },
                               { 0.56, 0.265 },
                               { 0.674, 0.265 },
                               { 0.675, 0.344 },
                               { 0.789, 0.344 },
                               { 0.789, 0.439 },
                               { 0.888, 0.439 } },
                             1, mirrored)
                .normalized();
    case MaterialShapes::Bun: // :350-359
        return customPolygon({ { 0.796, 0.5 },
                               { 0.853, 0.518, { 1 } },
                               { 0.992, 0.631, { 1 } },
                               { 0.968, 1, { 1 } } },
                             2, mirrored)
                .normalized();
    case MaterialShapes::Heart: // :362-371
        return customPolygon({ { 0.5, 0.268, { 0.016 } },
                               { 0.792, -0.066, { 0.958 } },
                               { 1.064, 0.276, { 1 } },
                               { 0.501, 0.946, { 0.129 } } },
                             1, mirrored)
                .normalized();
    }
    Q_UNREACHABLE_RETURN(RoundedPolygon());
}

} // namespace

RoundedPolygon MaterialShapes::polygon(Shape shape)
{
    if (shape < Circle || shape > Heart) {
        qWarning("Material3: MaterialShapes: %d is no shape", int(shape));
        shape = Circle;
    }
    // each made when it is first asked for, as the source's are (static final)
    static std::array<std::once_flag, count> made;
    static std::array<RoundedPolygon, count> shapes;
    std::call_once(made[shape], [shape] { shapes[shape] = make(shape); });
    return shapes[shape];
}

QList<RoundedPolygon> MaterialShapes::all()
{
    QList<RoundedPolygon> list;
    list.reserve(count);
    for (int i = 0; i < count; ++i)
        list.append(polygon(Shape(i)));
    return list;
}

} // namespace Material3
