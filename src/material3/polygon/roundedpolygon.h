// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its RoundedPolygon (shapes/rounded_polygon.dart),
// CornerRounding (shapes/corner_rounding.dart) and PolygonFeature (shapes/features.dart).
// That library is itself a port of the AndroidX library graphics-shapes (The Android Open
// Source Project, Apache License 2.0), as its files say.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: RP is shapes/rounded_polygon.dart, F is shapes/features.dart.

#pragma once

#include "cubicbezier.h"

#include <QtCore/QList>
#include <QtCore/QPointF>

#include <optional>

namespace Material3 {

// How a corner of a polygon is rounded: the source's CornerRounding
// (shapes/corner_rounding.dart:30-89). The radius of the circle that rounds it, and from 0 to
// 1 how far the curve runs on along the edges beyond that circle.
struct CornerRounding
{
    double radius = 0.0;
    double smoothing = 0.0;

    friend bool operator==(const CornerRounding &a, const CornerRounding &b)
    {
        return a.radius == b.radius && a.smoothing == b.smoothing;
    }
};

// A piece of the outline of a polygon: an edge or a corner, convex or concave, with its
// curves. The source's PolygonFeature, EdgeFeature and CornerFeature (F:30-240). A morph maps
// the corners of two shapes to each other and leaves the edges out.
struct PolygonFeature
{
    enum Kind {
        Edge,
        ConvexCorner,
        ConcaveCorner,
    };

    Kind kind = Edge;
    QList<CubicBezier> cubics;

    bool isEdge() const { return kind == Edge; }
    bool isCorner() const { return kind != Edge; }
    bool isConvexCorner() const { return kind == ConvexCorner; }
    bool isConcaveCorner() const { return kind == ConcaveCorner; }
    // An edge may be left out when shapes are mapped (F:171), a corner may not (F:214)
    bool isIgnorable() const { return kind == Edge; }

    // F:163-164, 202-205
    PolygonFeature transformed(const ShapePointTransformer &transformer) const;
    // The same feature the other way round; a corner then turns the other way (F:167-168,
    // 208-211)
    PolygonFeature reversed() const;

    friend bool operator==(const PolygonFeature &a, const PolygonFeature &b)
    {
        return a.kind == b.kind && a.cubics == b.cubics;
    }
};

// A polygon with rounded corners, as a closed row of cubic curves: the source's
// RoundedPolygon (RP:24-692). A value that never changes; a copy shares its curves.
//
//     const RoundedPolygon star = RoundedPolygon::star(8, 1.0, 0.8, { 0.15 });
//     const QList<CubicBezier> outline = star.normalized().cubics();
//
// The source throws for arguments it does not take. Here such a call prints a warning and
// gives the shape of no size, a point at the origin, which is also what the default
// constructor makes.
class RoundedPolygon
{
public:
    RoundedPolygon();
    // A regular polygon of numVertices corners on a circle of the radius around the center,
    // the first of them on the positive x axis (RP:38-55). perVertexRounding, when not
    // empty, has the rounding of each corner and wins over rounding.
    explicit RoundedPolygon(int numVertices, double radius = 1.0, QPointF center = {},
                            CornerRounding rounding = {},
                            const QList<CornerRounding> &perVertexRounding = {});

    // The polygon of the vertices, which run clockwise (RP:90-185). Without a center it is
    // the mean of the vertices.
    static RoundedPolygon fromVertices(const QList<QPointF> &vertices,
                                       CornerRounding rounding = {},
                                       const QList<CornerRounding> &perVertexRounding = {},
                                       std::optional<QPointF> center = std::nullopt);
    // A circle, as a polygon of numVertices corners rounded by the radius (RP:191-211)
    static RoundedPolygon circle(int numVertices = 8, double radius = 1.0, QPointF center = {});
    // RP:226-248
    static RoundedPolygon rectangle(double width = 2.0, double height = 2.0,
                                    CornerRounding rounding = {},
                                    const QList<CornerRounding> &perVertexRounding = {},
                                    QPointF center = {});
    // A star of numVerticesPerRadius points on the radius, with as many corners between them
    // on the inner radius (RP:265-302). innerRounding rounds those; without it, and without
    // perVertexRounding, every corner has rounding.
    static RoundedPolygon star(int numVerticesPerRadius, double radius = 1.0,
                               double innerRadius = 0.5, CornerRounding rounding = {},
                               std::optional<CornerRounding> innerRounding = std::nullopt,
                               const QList<CornerRounding> &perVertexRounding = {},
                               QPointF center = {});
    // A rectangle whose shorter sides are half circles (RP:313-336)
    static RoundedPolygon pill(double width = 2.0, double height = 1.0, double smoothing = 0.0,
                               QPointF center = {});
    // A star along the outline of a pill (RP:369-421). vertexSpacing of 0..1 says whether the
    // inner (0) or the outer (1) corners are spaced on the half circles as on the straight
    // sides; startLocation of 0..1 is where on the outline the first corner lies.
    static RoundedPolygon pillStar(double width = 2.0, double height = 1.0,
                                   int numVerticesPerRadius = 8, double innerRadiusRatio = 0.5,
                                   CornerRounding rounding = {},
                                   std::optional<CornerRounding> innerRounding = std::nullopt,
                                   const QList<CornerRounding> &perVertexRounding = {},
                                   double vertexSpacing = 0.5, double startLocation = 0.0,
                                   QPointF center = {});
    // The polygon of features that follow each other (RP:571-589). Without a center it is
    // the mean of the first anchors of their curves. Refused, as every call the source
    // throws for: fewer than two features, a feature without a curve, and curves that do
    // not begin where the one before ends, within a feature (F:80-107) or from one feature
    // to the next (RP:61-73).
    static RoundedPolygon fromFeatures(const QList<PolygonFeature> &features,
                                       std::optional<QPointF> center = std::nullopt);

    // RP:594-602. The curves are not those of the features one after the other: curves of
    // no length are left out, and the outline begins in the middle of the first corner
    // (RP:429-516).
    QList<PolygonFeature> features() const { return m_features; }
    QList<CubicBezier> cubics() const { return m_cubics; }
    QPointF center() const { return m_center; }

    // RP:606-610
    RoundedPolygon transformed(const ShapePointTransformer &transformer) const;
    // Moved and scaled into the unit square by its approximate bounds, in the middle of it
    // where it is not as wide as high (RP:521-534)
    RoundedPolygon normalized() const;

    // The square around the center that holds the shape however it is turned (RP:619-637),
    // its exact bounds and the faster ones of its anchors and control points (RP:644-665)
    ShapeBounds calculateMaxBounds() const;
    ShapeBounds calculateBounds() const;
    ShapeBounds calculateApproximateBounds() const;

    // RP:543-551. The numbers themselves: two QPointF are equal when they are near.
    friend bool operator==(const RoundedPolygon &a, const RoundedPolygon &b)
    {
        return a.m_center.x() == b.m_center.x() && a.m_center.y() == b.m_center.y()
                && a.m_features == b.m_features;
    }

private:
    RoundedPolygon(const QList<PolygonFeature> &features, QPointF center);

    QList<PolygonFeature> m_features;
    QPointF m_center;
    QList<CubicBezier> m_cubics;
};

} // namespace Material3
