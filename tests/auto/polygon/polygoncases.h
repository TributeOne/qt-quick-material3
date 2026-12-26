// SPDX-License-Identifier: BSD-3-Clause
#pragma once

#include "loadingindicator/loadingindicatormotion.h"
#include "polygon/materialshapes.h"
#include "polygon/roundedpolygon.h"

#include <QtTest/QTest>

#include <cmath>
#include <cstring>

// What the tests of the shapes share: the shapes of tools/polygon_reference by their names,
// and how a number is compared with the original's.
namespace PolygonCases {

using Material3::CornerRounding;
using Material3::CubicBezier;
using Material3::MaterialShapes;
using Material3::RoundedPolygon;

// The names of the catalog in the order of MaterialShapes::Shape, as the reference writes
// them: the source's
inline constexpr const char *catalogNames[] = {
    "circle",       "square",       "slanted",     "arch",        "semiCircle",
    "oval",         "pill",         "triangle",    "arrow",       "fan",
    "diamond",      "clamShell",    "pentagon",    "gem",         "sunny",
    "verySunny",    "cookie4Sided", "cookie6Sided", "cookie7Sided", "cookie9Sided",
    "cookie12Sided", "clover4Leaf", "clover8Leaf", "burst",       "softBurst",
    "boom",         "softBoom",     "flower",      "puffy",       "puffyDiamond",
    "ghostish",     "pixelCircle",  "pixelTriangle", "bun",       "heart",
};

// The first shape of the determinate loading indicator, the circle turned by
// LoadingIndicator._rotate (loading_indicator.dart:267, 273-283). The expressions of the turn
// are sums of two products, which a fused operation would round otherwise, so the test does
// not repeat them: this is the port's own.
inline RoundedPolygon rotatedCircle()
{
    return Material3::LoadingMotion::determinatePolygons().first();
}

// The shape of a name of the reference: one of the catalog, or one of its extras, made here
// as the reference makes it (tools/polygon_reference/test/polygon_reference_test.dart)
inline RoundedPolygon shapeNamed(const char *name)
{
    for (int i = 0; i < MaterialShapes::count; ++i) {
        if (std::strcmp(catalogNames[i], name) == 0)
            return MaterialShapes::polygon(MaterialShapes::Shape(i));
    }
    const auto is = [name](const char *other) { return std::strcmp(name, other) == 0; };
    if (is("x polygon5"))
        return RoundedPolygon(5);
    if (is("x polygon6 rounded"))
        return RoundedPolygon(6, 2, { 1, -1 }, CornerRounding { 0.4, 0.5 });
    if (is("x circle default"))
        return RoundedPolygon::circle();
    if (is("x rectangle smooth"))
        return RoundedPolygon::rectangle(4, 2, CornerRounding { 1.5, 1 });
    if (is("x star inner")) {
        return RoundedPolygon::star(5, 2, 0.9, CornerRounding { 0.3, 0 },
                                    CornerRounding { 0.2, 0.3 });
    }
    if (is("x pill"))
        return RoundedPolygon::pill();
    if (is("x pill smooth"))
        return RoundedPolygon::pill(1, 3, 0.6, { 2, 2 });
    if (is("x pillStar"))
        return RoundedPolygon::pillStar();
    if (is("x pillStar tall")) {
        return RoundedPolygon::pillStar(1, 2.5, 6, 0.7, CornerRounding { 0.1, 0 },
                                        CornerRounding { 0.05, 0.5 }, {}, 0.2, 0.3, { -1, 0.5 });
    }
    if (is("x rotated circle"))
        return rotatedCircle();
    if (is("x pentagon not normalized"))
        return RoundedPolygon(5, 3, { 4, 5 }, CornerRounding { 0.5, 0 });
    qFatal("no shape named %s", name);
    return {};
}

// How far a number of a shape may lie from the original's.
//
// The port evaluates the source's expressions in the source's order, in doubles, without
// fused multiply-adds (src/material3/polygon/cubicbezier.cpp), so each operation rounds as in
// the original, and a square root is the same number everywhere. Only sin, cos and atan2 of
// the C library can differ from the Dart VM's, by an ulp or so, 2.2e-16 of a value. Where
// they are the same, every number is the original's bit by bit: on macOS on arm64 all tables
// pass with a bound of 0, without optimization and with -O2, and each test says at its end
// how far its largest difference was.
//
// What an ulp becomes was measured there on the same tables, with the port built otherwise:
// with the sine and the cosine of an angle asked for at once, which is the library's other
// answer in the last digit, the largest difference is 1.7e-15; with fused operations
// 1.3e-14. The shapes are of the size 1 (the largest of the extras 5). 1e-12 leaves two
// digits of room for another C library, and is far below anything that is drawn. That bound
// does not tell a fused operation from none. So where the tables were written, on macOS on
// arm64, nothing is allowed: a number that is not the original's bit by bit fails there,
// which is what a fused operation, a merged sine and cosine or a changed C library gives.
// (After a change of the system's C library, write the tables again: tools/polygon_reference.)
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
inline constexpr double bound = 0.0;
#else
inline constexpr double bound = 1e-12;
#endif

// The largest difference a test has seen
inline double largestDifference = 0.0;

inline bool near(double actual, double expected)
{
    const double difference = std::abs(actual - expected);
    if (difference > largestDifference)
        largestDifference = difference;
    return difference <= bound;
}

inline QString differenceText(double actual, double expected)
{
    return QStringLiteral("%1 here, %2 in the original, %3 apart, %4 allowed")
            .arg(actual, 0, 'g', 17)
            .arg(expected, 0, 'g', 17)
            .arg(std::abs(actual - expected), 0, 'g', 3)
            .arg(bound, 0, 'g', 3);
}

} // namespace PolygonCases

#define COMPARE_NEAR(actual, expected)                                                         \
    QVERIFY2(PolygonCases::near((actual), (expected)),                                         \
             qPrintable(PolygonCases::differenceText((actual), (expected))))

// The eight numbers of a curve against a row of a table
#define COMPARE_CUBIC(cubic, row)                                                              \
    do {                                                                                       \
        COMPARE_NEAR((cubic).anchor0X, (row)[0]);                                              \
        COMPARE_NEAR((cubic).anchor0Y, (row)[1]);                                              \
        COMPARE_NEAR((cubic).control0X, (row)[2]);                                             \
        COMPARE_NEAR((cubic).control0Y, (row)[3]);                                             \
        COMPARE_NEAR((cubic).control1X, (row)[4]);                                             \
        COMPARE_NEAR((cubic).control1Y, (row)[5]);                                             \
        COMPARE_NEAR((cubic).anchor1X, (row)[6]);                                              \
        COMPARE_NEAR((cubic).anchor1Y, (row)[7]);                                              \
    } while (false)

#define COMPARE_BOUNDS(bounds, row)                                                            \
    do {                                                                                       \
        COMPARE_NEAR((bounds).left, (row)[0]);                                                 \
        COMPARE_NEAR((bounds).top, (row)[1]);                                                  \
        COMPARE_NEAR((bounds).right, (row)[2]);                                                \
        COMPARE_NEAR((bounds).bottom, (row)[3]);                                               \
    } while (false)
