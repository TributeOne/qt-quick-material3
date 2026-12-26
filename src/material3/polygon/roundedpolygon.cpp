// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see roundedpolygon.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: RP is shapes/rounded_polygon.dart, F is shapes/features.dart, U is
// shapes/utils.dart.

// No fused operations, as in cubicbezier.cpp
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "roundedpolygon.h"

#include "shapepoint_p.h"

#include <QtCore/qlogging.h>

#include <array>
#include <cmath>

namespace Material3 {

using namespace ShapeMath;

namespace {

constexpr double pi = 3.1415926535897932; // dart:math's pi

double square(double x) // U:37
{
    return x * x;
}

// U:29-34. The center is added also where it is the origin, as the source adds it.
ShapePoint radialToCartesian(double radius, double angleRadians, ShapePoint center = {})
{
    return ShapePoint(cosine(angleRadians), sine(angleRadians)) * radius + center;
}

ShapePoint interpolate(ShapePoint start, ShapePoint stop, double fraction) // U:58-60
{
    return { lerp(start.x, stop.x, fraction), lerp(start.y, stop.y, fraction) };
}

bool convex(ShapePoint previous, ShapePoint current, ShapePoint next) // U:94-96
{
    return (current - previous).turnsClockwiseTo(next - current);
}

ShapePoint calculateCenter(const QList<ShapePoint> &vertices) // RP:704-712
{
    double cumulativeX = 0.0;
    double cumulativeY = 0.0;
    for (const ShapePoint &vertex : vertices) {
        cumulativeX += vertex.x;
        cumulativeY += vertex.y;
    }
    return { cumulativeX / vertices.size(), cumulativeY / vertices.size() };
}

QList<ShapePoint> shapePoints(const QList<QPointF> &points)
{
    QList<ShapePoint> result;
    result.reserve(points.size());
    for (const QPointF &point : points)
        result.append(ShapePoint(point));
    return result;
}

// One corner of a polygon on its way to its curves: the source's _RoundedCorner (RP:734-949)
class RoundedCorner
{
public:
    RoundedCorner(ShapePoint p0, ShapePoint p1, ShapePoint p2, CornerRounding rounding)
        : p0(p0)
        , p1(p1)
        , p2(p2)
    {
        const ShapePoint v01 = p0 - p1; // RP:736-739
        const ShapePoint v21 = p2 - p1;
        const double d01 = v01.distance();
        const double d21 = v21.distance();

        if (d01 > 0 && d21 > 0) {
            d1 = v01 / d01;
            d2 = v21 / d21;
            cornerRadius = rounding.radius;
            smoothing = rounding.smoothing;
            // the cosine of the angle at p1 (RP:749), and its sine (RP:753)
            cosAngle = d1.dotProduct(d2);
            sinAngle = std::sqrt(1 - square(cosAngle));
            // how much of a side the rounding circle takes: tan(A/2) = sinA / (1 + cosA) =
            // radius / cut (RP:759)
            expectedRoundCut = (sinAngle > 1e-3) ? cornerRadius * (cosAngle + 1) / sinAngle : 0;
        }
        // else a side is empty and everything stays 0 (RP:760-769)
    }

    // The smoothing takes more of a side: nothing more at 0, as much again at 1 (RP:796)
    double expectedCut() const { return (1 + smoothing) * expectedRoundCut; }

    QList<CubicBezier> getCubics(double allowedCut0, double allowedCut1) const // RP:804-859
    {
        // the smaller cut decides the radius; what one side has more is for its smoothing
        const double allowedCut = dartMin(allowedCut0, allowedCut1);

        // nothing to round: a point (RP:810-815)
        if (expectedRoundCut < distanceEpsilon || allowedCut < distanceEpsilon
            || cornerRadius < distanceEpsilon) {
            return { CubicBezier::straightLine(p1.toPointF(), p1.toPointF()) };
        }

        const double actualRoundCut = dartMin(allowedCut, expectedRoundCut); // RP:818
        const double actualSmoothing0 = calculateActualSmoothingValue(allowedCut0);
        const double actualSmoothing1 = calculateActualSmoothingValue(allowedCut1);
        const double actualR = cornerRadius * actualRoundCut / expectedRoundCut; // RP:826
        // from the corner to the center of the rounding circle (RP:828-830)
        const double centerDistance = std::sqrt(square(actualR) + square(actualRoundCut));
        const ShapePoint center = p1 + ((d1 + d2) / 2).unitVector() * centerDistance;
        const ShapePoint circleIntersection0 = p1 + d1 * actualRoundCut;
        const ShapePoint circleIntersection2 = p1 + d2 * actualRoundCut;
        const CubicBezier flanking0
                = computeFlankingCurve(actualRoundCut, actualSmoothing0, p1, p0,
                                       circleIntersection0, circleIntersection2, center, actualR);
        const CubicBezier flanking2
                = computeFlankingCurve(actualRoundCut, actualSmoothing1, p1, p2,
                                       circleIntersection2, circleIntersection0, center, actualR)
                          .reversed();

        return { flanking0,
                 CubicBezier::circularArc(center.toPointF(), flanking0.anchor1(),
                                          flanking2.anchor0()),
                 flanking2 }; // RP:854-858
    }

    double expectedRoundCut = 0.0;

private:
    double calculateActualSmoothingValue(double allowedCut) const // RP:864-872
    {
        if (allowedCut > expectedCut())
            return smoothing;
        if (allowedCut > expectedRoundCut) {
            return smoothing * (allowedCut - expectedRoundCut)
                    / (expectedCut() - expectedRoundCut);
        }
        return 0;
    }

    // The curve from a side into the rounding circle (RP:887-926)
    static CubicBezier computeFlankingCurve(double actualRoundCut, double actualSmoothingValues,
                                            ShapePoint corner, ShapePoint sideStart,
                                            ShapePoint circleSegmentIntersection,
                                            ShapePoint otherCircleSegmentIntersection,
                                            ShapePoint circleCenter, double actualR)
    {
        const ShapePoint sideDirection = (sideStart - corner).unitVector(); // RP:898-899
        const ShapePoint curveStart
                = corner + sideDirection * actualRoundCut * (1 + actualSmoothingValues);

        // a part of the circle's section in proportion to 1 - smoothing (RP:904-908)
        const ShapePoint p = interpolate(
                circleSegmentIntersection,
                (circleSegmentIntersection + otherCircleSegmentIntersection) / 2,
                actualSmoothingValues);

        // the curve ends on the circle (RP:911)
        const ShapePoint curveEnd = circleCenter + (p - circleCenter).unitVector() * actualR;

        // where the circle's tangent there meets the side (RP:916-919)
        const ShapePoint circleTangent = (curveEnd - circleCenter).rotate90();
        const std::optional<ShapePoint> intersection
                = lineIntersection(sideStart, sideDirection, curveEnd, circleTangent);
        const ShapePoint anchorEnd = intersection ? *intersection : circleSegmentIntersection;

        const ShapePoint anchorStart = (curveStart + anchorEnd * 2) / 3; // RP:923

        return CubicBezier::fromPoints(curveStart.toPointF(), anchorStart.toPointF(),
                                       anchorEnd.toPointF(), curveEnd.toPointF());
    }

    static std::optional<ShapePoint> lineIntersection(ShapePoint p0, ShapePoint d0,
                                                      ShapePoint p1, ShapePoint d1)
    {
        const ShapePoint rotatedD1 = d1.rotate90(); // RP:931-947
        const double den = d0.dotProduct(rotatedD1);

        if (std::abs(den) < distanceEpsilon)
            return std::nullopt;

        const double num = (p1 - p0).dotProduct(rotatedD1);

        // the relative size too, without a division (RP:940-944)
        if (std::abs(den) < distanceEpsilon * std::abs(num))
            return std::nullopt;

        const double k = num / den;
        return p0 + d0 * k;
    }

    ShapePoint p0;
    ShapePoint p1;
    ShapePoint p2;
    ShapePoint d1;
    ShapePoint d2;
    double cornerRadius = 0.0;
    double smoothing = 0.0;
    double cosAngle = 0.0;
    double sinAngle = 0.0;
};

QList<ShapePoint> verticesFromNumVerts(int numVertices, double radius, ShapePoint center)
{
    QList<ShapePoint> result; // RP:951-956
    result.reserve(numVertices);
    for (int i = 0; i < numVertices; ++i)
        result.append(radialToCartesian(radius, pi / numVertices * 2 * i) + center);
    return result;
}

QList<ShapePoint> starVerticesFromNumVerts(int numVerticesPerRadius, double radius,
                                           double innerRadius, ShapePoint center)
{
    QList<ShapePoint> result; // RP:1082-1099
    result.reserve(numVerticesPerRadius * 2);
    for (int i = 0; i < numVerticesPerRadius; ++i) {
        result.append(radialToCartesian(radius, pi / numVerticesPerRadius * 2 * i) + center);
        result.append(radialToCartesian(innerRadius, pi / numVerticesPerRadius * (2 * i + 1))
                      + center);
    }
    return result;
}

// The vertices along the outline of a pill, each at its share of the perimeter
// (RP:958-1080)
QList<ShapePoint> pillStarVerticesFromNumVerts(int numVerticesPerRadius, double width,
                                               double height, double innerRadius,
                                               double vertexSpacing, double startLocation,
                                               ShapePoint center)
{
    const double endcapRadius = dartMin(width, height); // RP:976-980
    const double vSegLen = dartMax(height - width, 0.0);
    const double hSegLen = dartMax(width - height, 0.0);
    const double vSegHalf = vSegLen / 2;
    const double hSegHalf = hSegLen / 2;
    // RP:987, 990
    const double circlePerimeter = pi * 2 * endcapRadius * lerp(innerRadius, 1, vertexSpacing);
    const double perimeter = 2 * hSegLen + 2 * vSegLen + circlePerimeter;

    // where each part of the outline begins (RP:995-1006)
    std::array<double, 11> sections {};
    sections[0] = 0;
    sections[1] = vSegLen / 2;
    sections[2] = sections[1] + circlePerimeter / 4;
    sections[3] = sections[2] + hSegLen;
    sections[4] = sections[3] + circlePerimeter / 4;
    sections[5] = sections[4] + vSegLen;
    sections[6] = sections[5] + circlePerimeter / 4;
    sections[7] = sections[6] + hSegLen;
    sections[8] = sections[7] + circlePerimeter / 4;
    sections[9] = sections[8] + vSegLen / 2;
    sections[10] = perimeter;
    const int sectionCount = int(sections.size());

    const double tPerVertex = perimeter / (2 * numVerticesPerRadius); // RP:1011
    bool inner = false;
    int currSecIndex = 0;
    double secStart = 0.0;
    double secEnd = sections[1];
    double t = startLocation * perimeter; // RP:1026
    QList<ShapePoint> result;
    result.reserve(numVerticesPerRadius * 2);
    const ShapePoint rectBR(hSegHalf, vSegHalf);
    const ShapePoint rectBL(-hSegHalf, vSegHalf);
    const ShapePoint rectTL(-hSegHalf, -vSegHalf);
    const ShapePoint rectTR(hSegHalf, -vSegHalf);

    for (int i = 0; i < numVerticesPerRadius * 2; ++i) {
        // RP:1039-1049
        const double boundedT = dartModulo(t, perimeter);
        if (boundedT < secStart) {
            currSecIndex = 0;
            secStart = 0;
            secEnd = sections[1];
        }
        while (boundedT >= sections[(currSecIndex + 1) % sectionCount]) {
            currSecIndex = (currSecIndex + 1) % sectionCount;
            secStart = sections[currSecIndex];
            secEnd = sections[(currSecIndex + 1) % sectionCount];
        }

        const double tInSection = boundedT - secStart; // RP:1052-1053
        const double tProportion = tInSection / (secEnd - secStart);

        const double currRadius = inner ? (endcapRadius * innerRadius) : endcapRadius;
        ShapePoint vertex; // RP:1062-1073
        switch (currSecIndex) {
        case 0:
            vertex = { currRadius, tProportion * vSegHalf };
            break;
        case 1:
            vertex = radialToCartesian(currRadius, tProportion * pi / 2) + rectBR;
            break;
        case 2:
            vertex = { hSegHalf - tProportion * hSegLen, currRadius };
            break;
        case 3:
            vertex = radialToCartesian(currRadius, pi / 2 + (tProportion * pi / 2)) + rectBL;
            break;
        case 4:
            vertex = { -currRadius, vSegHalf - tProportion * vSegLen };
            break;
        case 5:
            vertex = radialToCartesian(currRadius, pi + (tProportion * pi / 2)) + rectTL;
            break;
        case 6:
            vertex = { -hSegHalf + tProportion * hSegLen, -currRadius };
            break;
        case 7:
            vertex = radialToCartesian(currRadius, pi * 1.5 + (tProportion * pi / 2)) + rectTR;
            break;
        default: // 8
            vertex = { currRadius, -vSegHalf + tProportion * vSegHalf };
            break;
        }
        result.append(vertex + center);
        t += tPerVertex;
        inner = !inner;
    }

    return result;
}

// The curves of a shape from those of its features (RP:429-516): without the ones of no
// length, begun in the middle of the first corner, and closed on the very point it began at
QList<CubicBezier> buildCubics(const QList<PolygonFeature> &features, QPointF center)
{
    QList<CubicBezier> cubics;

    std::optional<CubicBezier> firstCubic;
    std::optional<CubicBezier> lastCubic;
    QList<CubicBezier> firstFeatureSplitStart;
    QList<CubicBezier> firstFeatureSplitEnd;
    bool firstFeatureIsSplit = false;

    if (!features.isEmpty() && features[0].cubics.size() == 3) { // RP:441-446
        const CubicBezier centerCubic = features[0].cubics[1];
        const auto [start, end] = centerCubic.split(0.5);
        firstFeatureSplitStart = { features[0].cubics[0], start };
        firstFeatureSplitEnd = { end, features[0].cubics[2] };
        firstFeatureIsSplit = true;
    }

    // one past the features, for the first half of the first corner (RP:450-495)
    for (qsizetype i = 0; i <= features.size(); ++i) {
        QList<CubicBezier> featureCubics;

        if (i == 0 && firstFeatureIsSplit) {
            featureCubics = firstFeatureSplitEnd;
        } else if (i == features.size()) {
            if (firstFeatureIsSplit)
                featureCubics = firstFeatureSplitStart;
            else
                break;
        } else {
            featureCubics = features[i].cubics;
        }

        for (const CubicBezier &cubic : std::as_const(featureCubics)) {
            if (!cubic.isZeroLength()) {
                if (lastCubic)
                    cubics.append(*lastCubic);
                lastCubic = cubic;
                if (!firstCubic)
                    firstCubic = cubic;
            } else if (lastCubic) {
                // the last curve takes the end of the one that is dropped (RP:477-491)
                lastCubic->anchor1X = cubic.anchor1X;
                lastCubic->anchor1Y = cubic.anchor1Y;
            }
        }
    }

    if (lastCubic && firstCubic) { // RP:497-509
        lastCubic->anchor1X = firstCubic->anchor0X;
        lastCubic->anchor1Y = firstCubic->anchor0Y;
        cubics.append(*lastCubic);
    } else {
        // of no size (RP:511-512)
        cubics.append(CubicBezier::point(center));
    }

    return cubics;
}

void warnArgument(const char *message)
{
    qWarning("Material3: RoundedPolygon: %s", message);
}

// What a call gives that the source throws for: the shape of no size, with a warning
RoundedPolygon refused(const char *message)
{
    warnArgument(message);
    return {};
}

QList<CornerRounding> innerAndOuterRounding(int numVerticesPerRadius, CornerRounding rounding,
                                            const std::optional<CornerRounding> &innerRounding,
                                            const QList<CornerRounding> &perVertexRounding)
{
    // RP:284-292, 397-405
    if (!perVertexRounding.isEmpty() || !innerRounding)
        return perVertexRounding;
    QList<CornerRounding> result;
    result.reserve(numVerticesPerRadius * 2);
    for (int i = 0; i < numVerticesPerRadius; ++i) {
        result.append(rounding);
        result.append(*innerRounding);
    }
    return result;
}

} // namespace

PolygonFeature PolygonFeature::transformed(const ShapePointTransformer &transformer) const
{
    PolygonFeature result;
    result.kind = kind;
    result.cubics.reserve(cubics.size());
    for (const CubicBezier &cubic : cubics)
        result.cubics.append(cubic.transformed(transformer));
    return result;
}

PolygonFeature PolygonFeature::reversed() const
{
    PolygonFeature result;
    result.kind = kind == Edge ? Edge : kind == ConvexCorner ? ConcaveCorner : ConvexCorner;
    result.cubics.reserve(cubics.size());
    for (qsizetype i = cubics.size() - 1; i >= 0; --i)
        result.cubics.append(cubics[i].reversed());
    return result;
}

RoundedPolygon::RoundedPolygon()
    : m_cubics({ CubicBezier::point({}) })
{
}

RoundedPolygon::RoundedPolygon(const QList<PolygonFeature> &features, QPointF center)
    : m_features(features)
    , m_center(center)
    , m_cubics(buildCubics(features, center))
{
    // RP:61-73. The source throws for curves that do not follow each other, and no shape is
    // made of them here: the shape of no size. Nothing can give such features but
    // fromFeatures().
    CubicBezier prevCubic = m_cubics.last();
    for (const CubicBezier &cubic : std::as_const(m_cubics)) {
        if (std::abs(cubic.anchor0X - prevCubic.anchor1X) > distanceEpsilon
            || std::abs(cubic.anchor0Y - prevCubic.anchor1Y) > distanceEpsilon) {
            warnArgument("the curves of the features do not follow each other");
            *this = RoundedPolygon();
            return;
        }
        prevCubic = cubic;
    }
}

RoundedPolygon::RoundedPolygon(int numVertices, double radius, QPointF center,
                               CornerRounding rounding,
                               const QList<CornerRounding> &perVertexRounding)
{
    if (numVertices < 3) { // RP:45-47
        warnArgument("numVertices must be at least 3");
        *this = RoundedPolygon();
        return;
    }
    QList<QPointF> vertices;
    for (const ShapePoint &vertex : verticesFromNumVerts(numVertices, radius, ShapePoint(center)))
        vertices.append(vertex.toPointF());
    *this = fromVertices(vertices, rounding, perVertexRounding, center); // RP:49-54
}

RoundedPolygon RoundedPolygon::fromVertices(const QList<QPointF> &vertexPoints,
                                            CornerRounding rounding,
                                            const QList<CornerRounding> &perVertexRounding,
                                            std::optional<QPointF> center)
{
    if (vertexPoints.size() < 3) { // RP:96-104
        warnArgument("a polygon must have at least 3 vertices");
        return {};
    }
    if (!perVertexRounding.isEmpty() && perVertexRounding.size() != vertexPoints.size()) {
        warnArgument("perVertexRounding must be empty or have one entry for each vertex");
        return {};
    }
    const QList<ShapePoint> vertices = shapePoints(vertexPoints);
    const int n = int(vertices.size());

    QList<RoundedCorner> roundedCorners; // RP:107-115
    roundedCorners.reserve(n);
    for (int i = 0; i < n; ++i) {
        const CornerRounding vtxRounding
                = perVertexRounding.isEmpty() ? rounding : perVertexRounding[i];
        const int prevIndex = (i + n - 1) % n;
        const int nextIndex = (i + 1) % n;
        roundedCorners.append(
                RoundedCorner(vertices[prevIndex], vertices[i], vertices[nextIndex], vtxRounding));
    }

    // For each side, from corner i to corner i + 1: how much of the cut for the rounding and
    // how much of the cut for the smoothing there is room for; the rounding first
    // (RP:117-145)
    QList<std::pair<double, double>> cutAdjusts;
    cutAdjusts.reserve(n);
    for (int ix = 0; ix < n; ++ix) {
        const double expectedRoundCut = roundedCorners[ix].expectedRoundCut
                + roundedCorners[(ix + 1) % n].expectedRoundCut;
        const double expectedCut
                = roundedCorners[ix].expectedCut() + roundedCorners[(ix + 1) % n].expectedCut();
        const ShapePoint vtx = vertices[ix];
        const ShapePoint nextVtx = vertices[(ix + 1) % n];
        const double sideSize = (vtx - nextVtx).distance();

        if (expectedRoundCut > sideSize) {
            cutAdjusts.append({ sideSize / expectedRoundCut, 0.0 });
        } else if (expectedCut > sideSize) {
            cutAdjusts.append(
                    { 1.0, (sideSize - expectedRoundCut) / (expectedCut - expectedRoundCut) });
        } else {
            cutAdjusts.append({ 1.0, 1.0 });
        }
    }

    // the curves of each corner (RP:147-161)
    QList<QList<CubicBezier>> corners;
    corners.reserve(n);
    for (int i = 0; i < n; ++i) {
        // [0] for the side from the corner before, [1] for the side to the next
        double allowedCuts[2] = { 0.0, 0.0 };
        for (int delta = 0; delta <= 1; ++delta) {
            const auto [roundCutRatio, cutRatio] = cutAdjusts[(i + n - 1 + delta) % n];
            allowedCuts[delta] = roundedCorners[i].expectedRoundCut * roundCutRatio
                    + (roundedCorners[i].expectedCut() - roundedCorners[i].expectedRoundCut)
                            * cutRatio;
        }
        corners.append(roundedCorners[i].getCubics(allowedCuts[0], allowedCuts[1]));
    }

    // the corners, and between them the edges (RP:163-179)
    QList<PolygonFeature> tempFeatures;
    tempFeatures.reserve(2 * n);
    for (int i = 0; i < n; ++i) {
        const ShapePoint currVertex = vertices[i];
        const ShapePoint prevVertex = vertices[(i + n - 1) % n];
        const ShapePoint nextVertex = vertices[(i + 1) % n];
        const bool cvx = convex(prevVertex, currVertex, nextVertex);
        tempFeatures.append({ cvx ? PolygonFeature::ConvexCorner : PolygonFeature::ConcaveCorner,
                              corners[i] });
        tempFeatures.append(
                { PolygonFeature::Edge,
                  { CubicBezier::straightLine(corners[i].last().anchor1(),
                                              corners[(i + 1) % n].first().anchor0()) } });
    }

    // RP:181-184
    return fromFeatures(tempFeatures, center ? *center : calculateCenter(vertices).toPointF());
}

RoundedPolygon RoundedPolygon::circle(int numVertices, double radius, QPointF center)
{
    if (numVertices < 3) { // RP:196-198
        warnArgument("a circle must have at least three vertices");
        return {};
    }
    // half of the angle between two vertices, and the radius of the polygon whose rounded
    // corners make the circle (RP:201-210)
    const double theta = pi / numVertices;
    const double polygonRadius = radius / cosine(theta);
    return RoundedPolygon(numVertices, polygonRadius, center, CornerRounding { radius, 0.0 });
}

RoundedPolygon RoundedPolygon::rectangle(double width, double height, CornerRounding rounding,
                                         const QList<CornerRounding> &perVertexRounding,
                                         QPointF center)
{
    if (width <= 0 || height <= 0) { // RP:233-235
        warnArgument("a rectangle must have a positive width and height");
        return {};
    }

    const double left = center.x() - width / 2; // RP:237-240
    const double top = center.y() - height / 2;
    const double right = center.x() + width / 2;
    const double bottom = center.y() + height / 2;

    return fromVertices({ QPointF(right, bottom), QPointF(left, bottom), QPointF(left, top),
                          QPointF(right, top) },
                        rounding, perVertexRounding, center);
}

RoundedPolygon RoundedPolygon::star(int numVerticesPerRadius, double radius, double innerRadius,
                                    CornerRounding rounding,
                                    std::optional<CornerRounding> innerRounding,
                                    const QList<CornerRounding> &perVertexRounding,
                                    QPointF center)
{
    // RP:274-282
    if (numVerticesPerRadius < 3)
        return refused("numVerticesPerRadius must be at least 3");
    if (radius <= 0 || innerRadius <= 0)
        return refused("the radii of a star must both be greater than 0");
    if (innerRadius >= radius)
        return refused("innerRadius must be less than radius");

    QList<QPointF> vertices;
    for (const ShapePoint &vertex : starVerticesFromNumVerts(numVerticesPerRadius, radius,
                                                             innerRadius, ShapePoint(center))) {
        vertices.append(vertex.toPointF());
    }
    return fromVertices(vertices, rounding,
                        innerAndOuterRounding(numVerticesPerRadius, rounding, innerRounding,
                                              perVertexRounding),
                        center); // RP:296-301
}

RoundedPolygon RoundedPolygon::pill(double width, double height, double smoothing, QPointF center)
{
    if (width <= 0 || height <= 0) { // RP:319-321
        warnArgument("a pill must have a positive width and height");
        return {};
    }

    const double wHalf = width / 2;
    const double hHalf = height / 2;

    return fromVertices({ QPointF(wHalf + center.x(), hHalf + center.y()),
                          QPointF(-wHalf + center.x(), hHalf + center.y()),
                          QPointF(-wHalf + center.x(), -hHalf + center.y()),
                          QPointF(wHalf + center.x(), -hHalf + center.y()) },
                        CornerRounding { dartMin(wHalf, hHalf), smoothing }, {},
                        center); // RP:326-335
}

RoundedPolygon RoundedPolygon::pillStar(double width, double height, int numVerticesPerRadius,
                                        double innerRadiusRatio, CornerRounding rounding,
                                        std::optional<CornerRounding> innerRounding,
                                        const QList<CornerRounding> &perVertexRounding,
                                        double vertexSpacing, double startLocation,
                                        QPointF center)
{
    // RP:381-395
    if (numVerticesPerRadius < 3)
        return refused("numVerticesPerRadius must be at least 3");
    if (width <= 0 || height <= 0)
        return refused("a pill must have a positive width and height");
    if (innerRadiusRatio <= 0 || innerRadiusRatio > 1)
        return refused("innerRadiusRatio must be above 0 and at most 1");
    if (vertexSpacing < 0 || vertexSpacing > 1)
        return refused("vertexSpacing must be within 0 and 1");
    if (startLocation < 0 || startLocation > 1)
        return refused("startLocation must be within 0 and 1");

    QList<QPointF> vertices;
    for (const ShapePoint &vertex :
         pillStarVerticesFromNumVerts(numVerticesPerRadius, width, height, innerRadiusRatio,
                                      vertexSpacing, startLocation, ShapePoint(center))) {
        vertices.append(vertex.toPointF());
    }
    return fromVertices(vertices, rounding,
                        innerAndOuterRounding(numVerticesPerRadius, rounding, innerRounding,
                                              perVertexRounding),
                        center); // RP:407-420
}

RoundedPolygon RoundedPolygon::fromFeatures(const QList<PolygonFeature> &features,
                                            std::optional<QPointF> center)
{
    if (features.size() < 2) { // RP:572-574
        warnArgument("a polygon must have at least 2 features");
        return {};
    }
    // What the source asks of a feature where one is made (F:80-107): at least one curve,
    // and each curve begins where the one before it ends. A feature is a plain value here,
    // so it is asked where a shape is made of features.
    for (const PolygonFeature &feature : features) {
        if (feature.cubics.isEmpty())
            return refused("a feature needs at least one curve");
        for (qsizetype i = 1; i < feature.cubics.size(); ++i) {
            const CubicBezier &previous = feature.cubics[i - 1];
            const CubicBezier &cubic = feature.cubics[i];
            if (std::abs(cubic.anchor0X - previous.anchor1X) > distanceEpsilon
                || std::abs(cubic.anchor0Y - previous.anchor1Y) > distanceEpsilon) {
                return refused("the curves of a feature do not follow each other");
            }
        }
    }

    if (center)
        return RoundedPolygon(features, *center);

    QList<ShapePoint> vertices; // RP:580-588
    for (const PolygonFeature &feature : features) {
        for (const CubicBezier &cubic : feature.cubics)
            vertices.append({ cubic.anchor0X, cubic.anchor0Y });
    }
    return RoundedPolygon(features, calculateCenter(vertices).toPointF());
}

RoundedPolygon RoundedPolygon::transformed(const ShapePointTransformer &transformer) const
{
    QList<PolygonFeature> features; // RP:607-609
    features.reserve(m_features.size());
    for (const PolygonFeature &feature : m_features)
        features.append(feature.transformed(transformer));
    return RoundedPolygon(features, transformer(m_center.x(), m_center.y()));
}

RoundedPolygon RoundedPolygon::normalized() const
{
    const ShapeBounds bounds = calculateApproximateBounds(); // RP:522-533
    const double side = dartMax(bounds.width(), bounds.height());

    if (side < distanceEpsilon)
        return *this;

    // in the middle where the bounds are no square
    const double offsetX = (side - bounds.width()) / 2 - bounds.left;
    const double offsetY = (side - bounds.height()) / 2 - bounds.top;

    return transformed([offsetX, offsetY, side](double x, double y) {
        return QPointF((x + offsetX) / side, (y + offsetY) / side);
    });
}

ShapeBounds RoundedPolygon::calculateMaxBounds() const
{
    const ShapePoint center(m_center);
    double maxDistSquared = 0.0; // RP:620-636
    for (const CubicBezier &cubic : m_cubics) {
        const double anchorDistance
                = (ShapePoint(cubic.anchor0X, cubic.anchor0Y) - center).distanceSquared();
        const ShapePoint middlePoint(cubic.pointAtX(0.5), cubic.pointAtY(0.5));
        const double middleDistance = (middlePoint - center).distanceSquared();
        maxDistSquared = dartMax(maxDistSquared, dartMax(anchorDistance, middleDistance));
    }

    const double distance = std::sqrt(maxDistSquared);

    return { center.x - distance, center.y - distance, center.x + distance,
             center.y + distance };
}

ShapeBounds RoundedPolygon::calculateBounds() const
{
    ShapeBounds bounds = m_cubics.first().calculateBounds(); // RP:653-664
    for (qsizetype i = 1; i < m_cubics.size(); ++i)
        bounds = bounds.expandedToInclude(m_cubics[i].calculateBounds());
    return bounds;
}

ShapeBounds RoundedPolygon::calculateApproximateBounds() const
{
    ShapeBounds bounds = m_cubics.first().calculateApproximateBounds();
    for (qsizetype i = 1; i < m_cubics.size(); ++i)
        bounds = bounds.expandedToInclude(m_cubics[i].calculateApproximateBounds());
    return bounds;
}

} // namespace Material3
