// SPDX-License-Identifier: BSD-3-Clause
// Derived from the engine of the Flutter framework 3.47.9
// (https://github.com/flutter/flutter) and from Skia (https://skia.googlesource.com/skia),
// see physicalshadow.h.
// Copyright 2013 The Flutter Authors. Copyright 2017 Google LLC (Skia). Both used under
// the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

#include "physicalshadow.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

PhysicalShadow::Geometry PhysicalShadow::geometry(double elevation, double devicePixelRatio)
{
    Geometry geometry;
    if (!(elevation > 0.0) || !(devicePixelRatio > 0.0))
        return geometry;

    // The engine and Skia work in pixels of the screen; the height of the surface is
    // dpr * elevation (dl_sk_dispatcher.cc:353)
    const double height = devicePixelRatio * elevation;

    // AmbientBlurRadius (dl_canvas.cc:25-28, SkDrawShadowInfo.h:51-53)
    const double ambientOutset =
            std::min(height * ambientHeightFactor * ambientGeomFactor, maxAmbientRadius);
    // AmbientRecipAlpha (SkDrawShadowInfo.h:55-57)
    const double ambientRecipAlpha = 1.0 + std::max(height * ambientHeightFactor, 0.0);
    // SkShadowTessellator.cpp:931-932
    const double ambientInset = ambientOutset * ambientRecipAlpha - ambientOutset;

    // GetDirectionalParams (dl_canvas.cc:46-58, SkDrawShadowInfo.h:72-81) for the light
    // (0, -1, 1) with the radius 800 / 600: the blur radius, which is the spot shadow's
    // inset and outset alike (SkShadowTessellator.cpp:1032-1038), a scale of 1 and the
    // translation. The ratio of the heights has an upper bound far beyond any elevation.
    const double lightX = 0.0;
    const double lightY = -1.0;
    const double lightZ = 1.0;
    const double spotRadius = lightRadius / lightHeight * height;
    const double maxZRatio = 64.0 / (1.0 / 4096.0); // SkDrawShadowInfo.h:78
    const double zRatio = std::clamp(height / lightZ, 0.0, maxZRatio);
    const QPointF spotOffset(-zRatio * lightX, -zRatio * lightY);

    geometry.ambientOutset = ambientOutset / devicePixelRatio;
    geometry.ambientInset = ambientInset / devicePixelRatio;
    geometry.spotRadius = spotRadius / devicePixelRatio;
    geometry.spotOffset = spotOffset / devicePixelRatio;
    // as the engine computes the bounds of a shadow (dl_canvas.cc:101-109)
    geometry.margins = QMarginsF(
            std::max(geometry.ambientOutset, geometry.spotRadius - geometry.spotOffset.x()),
            std::max(geometry.ambientOutset, geometry.spotRadius - geometry.spotOffset.y()),
            std::max(geometry.ambientOutset, geometry.spotRadius + geometry.spotOffset.x()),
            std::max(geometry.ambientOutset, geometry.spotRadius + geometry.spotOffset.y()));
    return geometry;
}

QColor PhysicalShadow::ambientColor(QColor color)
{
    // SkColorSetA(color, kAmbientAlpha * alpha): the product is cut to a whole number
    // (dl_sk_dispatcher.cc:345-346). The ambient shadow has no color of its own
    // (SkShadowUtils.cpp:493).
    return QColor(0, 0, 0, int(ambientAlpha * color.alpha()));
}

QColor PhysicalShadow::spotColor(QColor color)
{
    // SkColorSetA(color, kSpotAlpha * alpha) (dl_sk_dispatcher.cc:347-348)
    const int inAlpha = int(spotAlpha * color.alpha());

    // SkShadowUtils::ComputeTonalColors (SkShadowUtils.cpp:496-540): a colored shadow under
    // a black one, as one color. Every number of it has its line of SkShadowUtils.cpp
    // beside it.
    const int red = color.red();
    const int green = color.green();
    const int blue = color.blue();
    const int max = std::max({ red, green, blue });
    const int min = std::min({ red, green, blue });
    const double luminance = 0.5 * (max + min) / 255.0; // 0.5 and 255: :501
    const double origA = inAlpha / 255.0; // 255: :502

    // 2.6, -2.66667 and 1.06667: :514
    const double alphaAdjust = (2.6 + (-2.66667 + 1.06667 * origA) * origA) * origA;
    // 3.544762, -4.891428 and 2.3466: :515
    double colorAlpha = (3.544762 + (-4.891428 + 2.3466 * luminance) * luminance) * luminance;
    colorAlpha = std::clamp(alphaAdjust * colorAlpha, 0.0, 1.0); // the bounds 0 and 1: :516
    // 1, 0.4 and the bounds 0 and 1: :522
    const double greyscaleAlpha = std::clamp(origA * (1.0 - 0.4 * luminance), 0.0, 1.0);

    const double colorScale = colorAlpha * (1.0 - greyscaleAlpha); // 1: :533
    const double tonalAlpha = colorScale + greyscaleAlpha;
    if (!(tonalAlpha > 0.0))
        return QColor(0, 0, 0, 0);
    const double unPremulScale = colorScale / tonalAlpha;
    return QColor(int(unPremulScale * red), int(unPremulScale * green),
                  int(unPremulScale * blue), int(tonalAlpha * 255.999)); // 255.999: :536
}

double PhysicalShadow::falloff(double t)
{
    // "x = 1 - x; exp(-x * x * 4) - 0.018f; ... now approximate with quartic"
    // (SkRasterPipeline_opts.h:5326-5336), the stage of Skia's Gaussian color filter, which
    // the shadows are drawn through (SkShadowUtils.cpp:657-660). The five coefficients
    // stand a second time in the shader, falloff() of elevationshadow.frag, which cannot
    // include this file: whoever changes one of them changes it in both places.
    static constexpr double c4 = -2.26661229133605957031; // SkRasterPipeline_opts.h:5331
    static constexpr double c3 = 2.89795351028442382812; // SkRasterPipeline_opts.h:5332
    static constexpr double c2 = 0.21345567703247070312; // SkRasterPipeline_opts.h:5333
    static constexpr double c1 = 0.15489584207534790039; // SkRasterPipeline_opts.h:5334
    static constexpr double c0 = 0.00030726194381713867; // SkRasterPipeline_opts.h:5335
    t = std::clamp(t, 0.0, 1.0);
    return t * (t * (t * (t * c4 + c3) + c2) + c1) + c0;
}

double PhysicalShadow::coverage(double distance, double inset, double outset)
{
    // The tessellated shadow has the alpha 0 on the ring at the outset, the alpha 1 on the
    // ring at the inset and all inside of it, and a linear ramp in between
    // (SkShadowTessellator.cpp:60-61, 263-360). Where a surface is too narrow for the
    // inset, Skia insets less and lowers the alpha of the inside so that the ramp keeps
    // its slope (SkShadowTessellator.cpp:288-298), which is this formula again: the
    // distance to the outline never gets that far inside.
    const double width = inset + outset;
    if (!(width > 0.0))
        return 0.0;
    return falloff((outset - distance) / width);
}

} // namespace Material3
