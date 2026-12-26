// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Morph (shapes/morph.dart), with what it measures
// and maps by (shapes/polygon_measure.dart, shapes/feature_mapping.dart,
// shapes/double_mapping.dart). That library is itself a port of the AndroidX library
// graphics-shapes (The Android Open Source Project, Apache License 2.0), as its files say.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: M is shapes/morph.dart.

#pragma once

#include "roundedpolygon.h"

#include <QtCore/QList>

#include <utility>

namespace Material3 {

// The way from one shape to another: the source's Morph (M:34-273). Making one is the work:
// the outlines of both are measured, their corners are mapped to each other, and both are
// cut into as many curves, pair by pair. Asking it for the curves at a progress is a
// weighted mean of each pair. A value that never changes.
//
//     const Morph morph(MaterialShapes::polygon(MaterialShapes::Circle),
//                       MaterialShapes::polygon(MaterialShapes::Heart));
//     const QList<CubicBezier> halfway = morph.toCubics(0.5);
//
// Two shapes that the source cannot map (it throws) give a morph without curves, with a
// warning. The source's assertions, which hold in its debug mode only, are not here: the
// ranges of a measured curve's progress (shapes/polygon_measure.dart:24-29, 254-266), that
// of a mapped progress (shapes/double_mapping.dart:31) and that both shapes are used up
// together (M:140).
class Morph
{
public:
    Morph() = default;
    Morph(const RoundedPolygon &start, const RoundedPolygon &end); // M:40

    RoundedPolygon start() const { return m_start; }
    RoundedPolygon end() const { return m_end; }

    // The curves at a progress: 0 the start, 1 the end, and beyond both what the same line
    // gives. The last curve ends on the very point the first begins at (M:177-208).
    QList<CubicBezier> toCubics(double progress) const;
    // How many curves that is
    qsizetype cubicCount() const { return m_morphMatch.size(); }

    // The bounds of both ends together (M:151, 157-158, 167)
    ShapeBounds calculateBounds() const;
    ShapeBounds calculateApproximateBounds() const;
    ShapeBounds calculateMaxBounds() const;

    // M:253-263
    friend bool operator==(const Morph &a, const Morph &b)
    {
        return a.m_start == b.m_start && a.m_end == b.m_end;
    }

private:
    RoundedPolygon m_start;
    RoundedPolygon m_end;
    // the curves of the start and of the end that belong together (M:52)
    QList<std::pair<CubicBezier, CubicBezier>> m_morphMatch;
};

} // namespace Material3
