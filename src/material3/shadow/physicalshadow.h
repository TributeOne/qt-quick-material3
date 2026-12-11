// SPDX-License-Identifier: BSD-3-Clause
// Derived from the engine of the Flutter framework 3.47.9
// (https://github.com/flutter/flutter, below engine/src/flutter/) and from Skia at the
// revision 8df24be6 that version of the engine is built with
// (https://skia.googlesource.com/skia, see cmake/SourcePin.cmake): the numbers below are those with which the engine draws the
// shadow of Canvas.drawShadow through Skia, and the formulas are Skia's for a shadow of a
// directional light.
// Copyright 2013 The Flutter Authors. Copyright 2017 Google LLC (Skia). Both used under
// the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtGui/QColor>
#include <QtCore/QMarginsF>
#include <QtCore/QPointF>

namespace Material3 {

// The shadow of a surface at an elevation, as numbers. The source's Material draws it with
// Canvas.drawShadow (material.dart:915-920; flutter: rendering/proxy_box.dart:2338), which
// the engine hands to Skia with a directional light (dl_sk_dispatcher.cc:332-357 below
// engine/src/flutter/display_list/skia/). Skia draws two layers, both the outline of the
// surface with a soft edge:
// - the ambient shadow, black and faint, in place, a little larger than the surface;
// - the spot shadow, in the shadow color, moved downward by the elevation, with an edge
//   that gets wider with the elevation.
// The edge of a layer is a ramp from 0, at its outset outside of the outline, to 1, at its
// inset inside of it, linear in the distance to the outline, which then goes through
// falloff().
//
// References without a path are to files of the engine below engine/src/flutter/ at
// Flutter 3.47.9 (display_list/skia/dl_sk_dispatcher.cc, display_list/dl_canvas.cc,
// display_list/dl_canvas.h) and to files of Skia (src/utils/SkShadowUtils.cpp,
// src/utils/SkShadowTessellator.cpp, src/core/SkDrawShadowInfo.h,
// src/opts/SkRasterPipeline_opts.h). The engine has a second renderer, Impeller, which
// draws one blurred layer instead (impeller/display_list/dl_dispatcher.cc:870-926). This
// is Skia's, because the reference images of this project are made by "flutter test",
// which runs the engine with Skia (flutter 3.47.9:
// packages/flutter_tools/lib/src/test/flutter_tester_device.dart:113-115).
struct PhysicalShadow
{
    // The share of the shadow color's alpha that each layer gets
    static constexpr double ambientAlpha = 0.039; // dl_sk_dispatcher.cc:338
    static constexpr double spotAlpha = 0.25; // dl_sk_dispatcher.cc:339

    // The light: its direction is (0, -1, 1), from above the top of the screen
    // (dl_sk_dispatcher.cc:354), and its size is the ratio of these two
    // (dl_sk_dispatcher.cc:355)
    static constexpr double lightHeight = 600.0; // dl_canvas.h:215
    static constexpr double lightRadius = 800.0; // dl_canvas.h:216

    // The ambient shadow reaches height * factor * factor beyond the outline, in pixels,
    // and no further than the maximum (dl_canvas.cc:17-28, SkDrawShadowInfo.h:37-53)
    static constexpr double ambientHeightFactor = 1.0 / 128.0; // dl_canvas.cc:17
    static constexpr double ambientGeomFactor = 64.0; // dl_canvas.cc:18
    static constexpr double maxAmbientRadius = 150.0; // dl_canvas.cc:22-23

    // All lengths are in units of the scene, with y downward.
    struct Geometry
    {
        // the ramp of the ambient shadow: this far outside of the outline ...
        double ambientOutset = 0.0;
        // ... and this far inside
        double ambientInset = 0.0;
        // the ramp of the spot shadow reaches this far to both sides of its outline
        double spotRadius = 0.0;
        // by which the spot shadow's outline is moved
        QPointF spotOffset;
        // how far the two layers reach beyond the surface on each side
        QMarginsF margins;
    };

    // The geometry at an elevation in units of the scene, on a screen with the given
    // number of pixels for a unit. Without an elevation there is no shadow
    // (flutter: rendering/proxy_box.dart:2337).
    static Geometry geometry(double elevation, double devicePixelRatio);

    // The colors of the two layers for a shadow color, not premultiplied
    static QColor ambientColor(QColor color);
    static QColor spotColor(QColor color);

    // What Skia makes of the ramp, 0 to 1: its stand-in for a Gaussian edge
    static double falloff(double t);

    // The share of a layer's color at a signed distance to the layer's outline (negative
    // inside), for the layer's inset and outset
    static double coverage(double distance, double inset, double outset);
};

} // namespace Material3
