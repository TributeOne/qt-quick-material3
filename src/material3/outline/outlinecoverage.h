// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages), the Flutter framework 3.47.9
// (https://github.com/flutter/flutter) and Skia at the revision 8df24be6 the framework's
// engine is built with (https://skia.googlesource.com/skia, see cmake/SourcePin.cmake): the
// outline of a rounded rectangle as the borders paint it (StadiumBorder.paint,
// OutlineInputBorder.paint) and as Skia then strokes and fills it on the CPU.
// Copyright 2013 and 2014 The Flutter Authors. Copyright 2006 and 2008 The Android Open
// Source Project (Skia). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// The Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QSizeF>

#include <array>

namespace Material3 {

// The geometry of an outline in pixels of the screen (device pixels), in the frame of the
// item: the origin is the item's top left corner. outlineGeometry() makes it from the
// properties of Outline.
struct OutlineGeometry
{
    // the item's box
    double width = 0.0;
    double height = 0.0;
    // the outer corner radii as they are drawn: top left, top right, bottom left, bottom
    // right
    std::array<double, 4> radii {};
    // the width of the stroke, at most half of the shorter side; 0 draws nothing
    double stroke = 0.0;
    // the gap in the top edge, from the item's left edge; none when gapEnd <= gapStart
    double gapStart = 0.0;
    double gapEnd = 0.0;
};

// The geometry of the outline of an item of the given size, in the item's units, on a screen
// with the given ratio of device pixels to the item's units. The radii are scaled down
// together when they are too long for the item (scaledCornerRadii in ink/inkripple.h); the
// stroke is limited to half of the shorter side; the gap is limited to the straight part of
// the top edge, between the top left and the top right radius.
OutlineGeometry outlineGeometry(QSizeF size, double devicePixelRatio, double strokeWidth,
                                double topLeftRadius, double topRightRadius,
                                double bottomLeftRadius, double bottomRightRadius,
                                double gapStart, double gapExtent);

// The share of the device pixel whose top left corner is at (x, y) in the frame of the
// geometry that the stroke covers, from 0 to 1: what outline.frag computes for the fragment
// of that pixel, with the same formula.
//
// The stroke is what Skia makes of the framework's stroked rounded rectangle at the center
// line, not the exact ring of two rounded rectangles. Straight edges are exact. In a corner,
// each edge of the stroke is a circle's arc, which Skia's stroker approximates by quadratic
// pieces that bulge outward (SkStroke.cpp:1056-1118, 1246-1279) and its scan converter
// approximates again by chords with snapped ends before it covers them
// (SkAnalyticEdge.cpp:323-510). The model rebuilds the piece and the few chords next to the
// pixel and covers the pixel by them; see outlinecoverage.cpp.
double outlineCoverage(const OutlineGeometry &geometry, double x, double y);

// The number of quadratic pieces by which Skia's stroker approximates a quarter circle of
// the given radius in device pixels: 1, 2 or 4. 0 for radii above 1122 device pixels, where
// the model takes the exact arc instead of the 6 and more pieces of the stroker.
int outlineCornerPieces(double radius);

} // namespace Material3
