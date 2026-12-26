// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see elevationoverlay.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "elevationoverlay.h"

#include <cmath>
#include <iterator>

namespace Material3 {

// _ElevationOpacity (elevation_overlay.dart:152-157)
struct ElevationOpacity
{
    double elevation;
    double opacity;
};

// _surfaceTintElevationOpacities (elevation_overlay.dart:163-170)
static const ElevationOpacity surfaceTintElevationOpacities[] = {
    { 0.0, 0.0 }, // elevation level 0, :164
    { 1.0, 0.05 }, // elevation level 1, :165
    { 3.0, 0.08 }, // elevation level 2, :166
    { 6.0, 0.11 }, // elevation level 3, :167
    { 8.0, 0.12 }, // elevation level 4, :168
    { 12.0, 0.14 }, // elevation level 5, :169
};

// _surfaceTintOpacityForElevation (elevation_overlay.dart:45-67): the opacity from the
// table, interpolated between two entries and clamped to the first and the last one
static double surfaceTintOpacityForElevation(double elevation)
{
    const ElevationOpacity *const table = surfaceTintElevationOpacities;
    const int length = int(std::size(surfaceTintElevationOpacities));
    if (elevation < table[0].elevation) // :46-49
        return table[0].opacity;

    // :52-60
    int index = 0;
    while (elevation >= table[index].elevation) {
        if (elevation == table[index].elevation || index + 1 == length)
            return table[index].opacity;
        index += 1;
    }

    // :63-66
    const ElevationOpacity &lower = table[index - 1];
    const ElevationOpacity &upper = table[index];
    const double t = (elevation - lower.elevation) / (upper.elevation - lower.elevation);
    return lower.opacity + t * (upper.opacity - lower.opacity);
}

ElevationOverlay::ElevationOverlay(QObject *parent)
    : QObject(parent)
{
}

QColor ElevationOverlay::applySurfaceTint(const QColor &color, const QColor &surfaceTint,
                                          double elevation)
{
    // elevation_overlay.dart:32: no tint, or Colors.transparent, which is transparent black
    // (colors.dart:292). A tint of another color with the alpha 0 is not that and is applied.
    if (!surfaceTint.isValid() || quint64(surfaceTint.rgba64()) == 0)
        return color; // :38

    // :34, withOpacity (flutter: dart:ui painting.dart:345-348): the tint with its alpha
    // replaced, which keeps 8 bits of the opacity and of the tint's channels
    const double alpha = std::round(255.0 * surfaceTintOpacityForElevation(elevation)) / 255.0;
    const double red = surfaceTint.red() / 255.0;
    const double green = surfaceTint.green() / 255.0;
    const double blue = surfaceTint.blue() / 255.0;

    // :33, Color.alphaBlend (flutter: dart:ui painting.dart:468-500). The result is not
    // rounded to 8 bits, as it is not in the source.
    if (alpha == 0.0)
        return color; // painting.dart:472-475
    const double invAlpha = 1.0 - alpha;
    double backAlpha = color.alphaF();
    if (backAlpha == 1.0) {
        // painting.dart:478-486
        return QColor::fromRgbF(float(alpha * red + invAlpha * color.redF()),
                                float(alpha * green + invAlpha * color.greenF()),
                                float(alpha * blue + invAlpha * color.blueF()), 1.0f);
    }
    // painting.dart:488-498
    backAlpha = backAlpha * invAlpha;
    const double outAlpha = alpha + backAlpha;
    return QColor::fromRgbF(float((red * alpha + color.redF() * backAlpha) / outAlpha),
                            float((green * alpha + color.greenF() * backAlpha) / outAlpha),
                            float((blue * alpha + color.blueF() * backAlpha) / outAlpha),
                            float(outAlpha));
}

} // namespace Material3
