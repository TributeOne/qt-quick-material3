// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, the Flutter framework and Skia, see
// outlinecoverage.h.
// Copyright 2013 and 2014 The Flutter Authors. Copyright 2006 and 2008 The Android Open
// Source Project (Skia). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// The Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// What the source does. StadiumBorder.paint and OutlineInputBorder.paint stroke a rounded
// rectangle at the center line of the stroke, half the width inside the box
// (flutter: painting/stadium_border.dart:116; input_border.dart:552-555), and with a gap a
// path of lines and arcs along the same line with butt ends (input_border.dart:437-528,
// 556-567). The engine hands that to Skia, which strokes it in the item's units with a
// tolerance of a quarter device pixel (SkDraw.cpp:1048-1049; SkStroke.cpp:435) and fills
// the result with its analytic antialiasing. A corner of the rounded rectangle is a conic
// of weight sqrt(1/2) (SkPathRawShapes.cpp:60-63). For each side of the stroke, Skia's
// stroker puts quadratic pieces along the offset curve, splitting the conic's parameter in
// halves until a piece is close enough (SkStroke.cpp:783-786, 1056-1118, 1246-1279). A
// piece runs from the offset curve at one end to the offset curve at the other, with its
// control point where the two tangents meet, so it bulges outward between its ends. The
// scan converter then replaces each piece by 2 to 64 chords at equal steps of its
// parameter (SkAnalyticEdge.cpp:323-423), snaps their ends to a quarter pixel in y, or to a
// whole pixel when a step is at least 2 pixels high, moving x along the chord
// (SkAnalyticEdge.cpp:448-510; SkAnalyticEdge.h:54-60), and covers the pixels by the area
// under the chords. The result is a corner whose stroke is wider than the geometry's along
// the diagonal: 4.8 device pixels where the ring of two arcs has 4.2 in the outlined text
// field at a ratio of 3.
//
// What the model does, per pixel and with a bounded amount of work: the pixel is covered by
// the outer rounded rectangle minus the inner one. On a straight edge that is the exact area.
// In a corner it takes the stroker's piece that holds the pixel's angle, its chords next to
// the pixel (the one at the pixel's angle and its two neighbours), snapped as the scan
// converter snaps them, and the area of the pixel on the inner side of each chord's line;
// the smallest of the three is the coverage. Where it deviates from Skia:
// - The snapped end of a chord after a high step moves along the line through the two
//   unsnapped ends; Skia moves it along the line from the previous snapped end, which
//   would chain all chords of a piece. The two differ by less than a hundredth of a pixel
//   in the reference pictures.
// - The pieces of the stroker are taken as exact quarter-circle pieces, split at the angles
//   that the conic's parameters 0.25, 0.5 and 0.75 have; their points are cut to 1/256 pixel
//   as Skia's are, but the chords' ends are then computed exactly, where Skia steps in
//   fixed point.
// - Above an offset radius of 1122 device pixels the arc is exact; Skia takes 6 or more
//   pieces there.
// - The area by a chord is that of a half plane; where a chord ends inside the pixel, the
//   smallest of the three areas stands for the area under the polygon.
// - An inner corner whose radius would be negative (a stroke wider than the outer radius)
//   is a sharp corner.
// - Skia snaps the y of every edge's ends to a quarter pixel, also those of the straight
//   edges; here the straight edges stay where the geometry puts them.

#include "outlinecoverage.h"

#include "ink/inkripple.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

namespace {

constexpr double pi = 3.14159265358979323846;

// The offset radii, in device pixels, up to which the stroker's test of a piece
// (SkStroke.cpp:1056-1118, tolerance a quarter pixel) accepts one quadratic piece for a
// quarter circle, then two, then four. Found by running that test on quarter circles of
// growing radius; the first is (1/4) / ((cos 45° + 1 / cos 45°) / 2 - 1).
constexpr double onePieceLimit = 4.1213203;
constexpr double twoPiecesLimit = 76.694;
constexpr double fourPiecesLimit = 1122.03;

// The angle, from the start of a quarter circle, at which a conic of weight sqrt(1/2) has the
// parameter 0.25, where the stroker splits it into four
constexpr double quarterSplitAngle = 21.598160983692445 * pi / 180.0;
// its cosine and sine, and those of 45 degrees
constexpr double quarterSplitCos = 0.9297883010624303;
constexpr double quarterSplitSin = 0.3680947095618728;
constexpr double halfSqrt2 = 0.7071067811865476;

struct Point
{
    double x;
    double y;
};

// The share of a pixel, the unit square around its center, that lies on the inner side of a
// line: distance is that of the pixel's center from the line, positive outside, along the
// line's unit normal (nx, ny).
double halfPlaneCoverage(double distance, double nx, double ny)
{
    const double a = std::max(std::abs(nx), std::abs(ny));
    const double b = std::min(std::abs(nx), std::abs(ny));
    const double half = (a + b) / 2.0;
    if (distance >= half)
        return 0.0;
    if (distance <= -half)
        return 1.0;
    if (std::abs(distance) <= (a - b) / 2.0)
        return 0.5 - distance / a;
    const double rest = half - std::abs(distance);
    const double corner = rest * rest / (2.0 * a * b);
    return distance > 0.0 ? corner : 1.0 - corner;
}

// SnapY (SkAnalyticEdge.h:56-60): to the nearest quarter pixel
double snapToQuarter(double y)
{
    return std::floor(y * 4.0 + 0.5) / 4.0;
}

// The share of the pixel [0, 1] x [0, 1] that lies inside a corner arc, of center c and the
// given radius, as Skia covers it. The arc lies on the side (sx, sy) of its center: (-1, -1)
// is a top left corner. The pixel lies in the corner's quadrant.
double arcCoverage(Point c, double radius, double sx, double sy)
{
    const double px = 0.5 - c.x;
    const double py = 0.5 - c.y;
    const double r = std::hypot(px, py);
    if (r == 0.0)
        return 1.0;
    const int pieces = outlineCornerPieces(radius);
    if (pieces == 0)
        return halfPlaneCoverage(r - radius, px / r, py / r);

    // the pixel's angle in the corner, 0 where the arc meets the vertical edge
    const double angle = std::clamp(std::atan2(sy * py, sx * px), 0.0, pi / 2.0);

    // The stroker's piece that holds it, by the indices of its ends in the table of the
    // angles where pieces end. The ends' directions come from a table too, not from sine and
    // cosine at run time: a chord's end can lie within a thousandth of a pixel of a place
    // where its snapping jumps (a quarter pixel in y), and the GPU's sine and cosine in a
    // shader are not that exact.
    const std::array<double, 5> bounds { 0.0, quarterSplitAngle, pi / 4.0,
                                         pi / 2.0 - quarterSplitAngle, pi / 2.0 };
    const std::array<Point, 5> directions { Point { 1.0, 0.0 },
                                            Point { quarterSplitCos, quarterSplitSin },
                                            Point { halfSqrt2, halfSqrt2 },
                                            Point { quarterSplitSin, quarterSplitCos },
                                            Point { 0.0, 1.0 } };
    int first = 0;
    int last = 4;
    if (pieces == 2) {
        (angle < pi / 4.0 ? last : first) = 2;
    } else if (pieces == 4) {
        while (first < 3 && angle >= bounds[first + 1])
            ++first;
        last = first + 1;
    }
    const double halfAngle = (bounds[last] - bounds[first]) / 2.0;
    const double middle = (bounds[first] + bounds[last]) / 2.0;
    // the piece: its ends on the circle, its control point where their tangents meet, at
    // radius / cos(half angle) along the sum of the ends' directions
    const Point u0 = directions[first];
    const Point u2 = directions[last];
    const double toControl = radius / (1.0 + u0.x * u2.x + u0.y * u2.y);
    // Skia takes the piece's points in 1/256 pixel, cut toward zero, which for the positive
    // coordinates of a picture is down (SkAnalyticEdge.cpp:335-341). The pixel's frame is
    // the picture's moved by whole pixels, so cutting down there is the same.
    const auto inSkiaUnits = [](double x, double y) {
        return Point { std::floor(x * 256.0) / 256.0, std::floor(y * 256.0) / 256.0 };
    };
    const Point q0 = inSkiaUnits(c.x + sx * radius * u0.x, c.y + sy * radius * u0.y);
    const Point q1 = inSkiaUnits(c.x + sx * toControl * (u0.x + u2.x),
                                 c.y + sy * toControl * (u0.y + u2.y));
    const Point q2 = inSkiaUnits(c.x + sx * radius * u2.x, c.y + sy * radius * u2.y);

    // The number of chords: diff_to_shift of the distance of the control point from the
    // middle of the ends, in those units (SkAnalyticEdge.cpp:289-300, 365-378)
    const auto quarterOfOffset = [](double control, double a, double b) {
        const int offset = int(std::lround((2.0 * control - a - b) * 256.0));
        return std::abs(offset >> 2);
    };
    const int dx = quarterOfOffset(q1.x, q0.x, q2.x);
    const int dy = quarterOfOffset(q1.y, q0.y, q2.y);
    int distance = dx > dy ? dx + (dy >> 1) : dy + (dx >> 1);
    distance = (distance + 16) >> 5;
    int bits = 0;
    while (distance >> bits)
        ++bits;
    const int shift = std::clamp(bits >> 1, 1, 6);
    const int count = 1 << shift;

    // The piece's parameter at the pixel's angle. In the piece's own frame, rotated so that
    // its middle lies on the x axis, the point of parameter (1 + u) / 2 is
    // (radius / 2 (cos a (1 + u²) + (1 - u²) / cos a), radius sin a u), with a the half angle;
    // this solves for the u whose point lies at the pixel's angle.
    const double tangent = std::tan(angle - middle);
    const double cosA = std::cos(halfAngle);
    const double sinA = std::sin(halfAngle);
    const double a2 = tangent * (cosA - 1.0 / cosA) / 2.0;
    const double a0 = tangent * (cosA + 1.0 / cosA) / 2.0;
    const double u = 2.0 * a0 / (sinA + std::sqrt(std::max(sinA * sinA - 4.0 * a2 * a0, 0.0)));
    const double parameter = std::clamp((u + 1.0) / 2.0, 0.0, 1.0);

    // Skia walks every piece from its top to its bottom (SkAnalyticEdge.cpp:346-351)
    const bool down = q0.y <= q2.y;
    const auto curve = [&](int step) {
        const double t = down ? double(step) / count : 1.0 - double(step) / count;
        const double s = 1.0 - t;
        return Point { s * s * q0.x + 2.0 * s * t * q1.x + t * t * q2.x,
                       s * s * q0.y + 2.0 * s * t * q1.y + t * t * q2.y };
    };
    const double lastY = snapToQuarter(curve(count).y);
    // the end of the chords at a step, snapped (SkAnalyticEdge.cpp:437-443, 460-498)
    const auto snapped = [&](int step) {
        const Point point = curve(step);
        if (step == 0)
            return Point { point.x, snapToQuarter(point.y) };
        if (step == count)
            return Point { point.x, lastY };
        const Point previous = curve(step - 1);
        const double stepX = point.x - previous.x;
        const double stepY = point.y - previous.y;
        if (std::abs(stepY) >= 2.0 && std::abs(stepY) * 64.0 > std::abs(stepX)) {
            const double y = std::min(lastY, std::floor(point.y + 0.5));
            return Point { point.x - stepX / stepY * (point.y - y), y };
        }
        return Point { point.x, std::min(lastY, snapToQuarter(point.y)) };
    };

    const int step = std::min(int((down ? parameter : 1.0 - parameter) * count), count - 1);
    double coverage = 1.0;
    Point from = snapped(std::max(step - 1, 0));
    for (int chord = std::max(step - 1, 0); chord <= std::min(step + 1, count - 1); ++chord) {
        const Point to = snapped(chord + 1);
        const double ex = to.x - from.x;
        const double ey = to.y - from.y;
        const double length = std::hypot(ex, ey);
        if (length > 1e-9) {
            double nx = ey / length;
            double ny = -ex / length;
            // the normal points away from the center
            if (nx * (c.x - from.x) + ny * (c.y - from.y) > 0.0) {
                nx = -nx;
                ny = -ny;
            }
            const double d = (0.5 - from.x) * nx + (0.5 - from.y) * ny;
            coverage = std::min(coverage, halfPlaneCoverage(d, nx, ny));
        }
        from = to;
    }
    return coverage;
}

// The share of the pixel [0, 1] x [0, 1] inside a rounded rectangle given in the pixel's
// frame, as Skia covers it
double roundedRectangleCoverage(double left, double top, double right, double bottom,
                                const std::array<double, 4> &radii)
{
    if (right <= left || bottom <= top)
        return 0.0;
    const double coverX = std::clamp(std::min(right, 1.0) - std::max(left, 0.0), 0.0, 1.0);
    const double coverY = std::clamp(std::min(bottom, 1.0) - std::max(top, 0.0), 0.0, 1.0);
    if (coverX <= 0.0 || coverY <= 0.0)
        return 0.0;
    // the corner of the quarter the pixel's center lies in
    const bool isLeft = 0.5 < (left + right) / 2.0;
    const bool isTop = 0.5 < (top + bottom) / 2.0;
    const double radius = radii[(isLeft ? 0 : 1) + (isTop ? 0 : 2)];
    const double sx = isLeft ? -1.0 : 1.0;
    const double sy = isTop ? -1.0 : 1.0;
    const Point center { (isLeft ? left : right) - sx * radius,
                         (isTop ? top : bottom) - sy * radius };
    if (radius > 0.0 && sx * (0.5 - center.x) > 0.0 && sy * (0.5 - center.y) > 0.0)
        return std::min({ arcCoverage(center, radius, sx, sy), coverX, coverY });
    return coverX * coverY;
}

} // namespace

int outlineCornerPieces(double radius)
{
    if (radius <= onePieceLimit)
        return 1;
    if (radius <= twoPiecesLimit)
        return 2;
    if (radius <= fourPiecesLimit)
        return 4;
    return 0;
}

OutlineGeometry outlineGeometry(QSizeF size, double devicePixelRatio, double strokeWidth,
                                double topLeftRadius, double topRightRadius,
                                double bottomLeftRadius, double bottomRightRadius,
                                double gapStart, double gapExtent)
{
    OutlineGeometry geometry;
    const double ratio = devicePixelRatio > 0.0 ? devicePixelRatio : 1.0;
    const double width = std::max(size.width(), 0.0);
    const double height = std::max(size.height(), 0.0);
    geometry.width = width * ratio;
    geometry.height = height * ratio;
    const std::array<double, 4> radii = scaledCornerRadii(
            QSizeF(width, height), topLeftRadius, topRightRadius, bottomLeftRadius,
            bottomRightRadius);
    for (int i = 0; i < 4; ++i)
        geometry.radii[i] = radii[i] * ratio;
    geometry.stroke = std::clamp(strokeWidth, 0.0, std::min(width, height) / 2.0) * ratio;
    if (gapExtent > 0.0) {
        // the straight part of the top edge (the source lets the gap reach into the
        // corners, input_border.dart:472-506)
        const double low = geometry.radii[0];
        const double high = std::max(geometry.width - geometry.radii[1], low);
        geometry.gapStart = std::clamp(gapStart * ratio, low, high);
        geometry.gapEnd = std::clamp((gapStart + gapExtent) * ratio, low, high);
    }
    return geometry;
}

double outlineCoverage(const OutlineGeometry &geometry, double x, double y)
{
    if (geometry.stroke <= 0.0 || geometry.width <= 0.0 || geometry.height <= 0.0)
        return 0.0;
    // the box in the frame of the pixel, whose corners are whole numbers
    const double left = -x;
    const double top = -y;
    const double right = geometry.width - x;
    const double bottom = geometry.height - y;
    const double outer = roundedRectangleCoverage(left, top, right, bottom, geometry.radii);
    if (outer <= 0.0)
        return 0.0;
    const double stroke = geometry.stroke;
    std::array<double, 4> innerRadii;
    for (int i = 0; i < 4; ++i)
        innerRadii[i] = std::max(geometry.radii[i] - stroke, 0.0);
    const double inner = roundedRectangleCoverage(left + stroke, top + stroke, right - stroke,
                                                  bottom - stroke, innerRadii);
    double coverage = std::max(outer - inner, 0.0);
    if (geometry.gapEnd > geometry.gapStart && y + 0.5 < geometry.height / 2.0) {
        // butt ends: the share of the pixel's columns inside the gap is taken out
        const double inGap = std::clamp(std::min(x + 1.0, geometry.gapEnd)
                                                - std::max(x, geometry.gapStart),
                                        0.0, 1.0);
        coverage *= 1.0 - inGap;
    }
    return coverage;
}

} // namespace Material3
