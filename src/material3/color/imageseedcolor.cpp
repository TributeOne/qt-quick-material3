// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see imageseedcolor.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "imageseedcolor.h"

#include "colorquantizer.h"
#include "colorscore.h"

#include <QtGui/QColorSpace>

#include <algorithm>
#include <cmath>
#include <optional>

namespace Material3 {

// The source hands the bytes of the image, R, G, B, A, to the quantizer as 32-bit numbers
// (color_scheme.dart:1929-1932). On a little-endian processor that is AABBGGRR, which the
// quantizer takes for AARRGGBB: it cuts and measures the colors with red and blue in each
// other's place, and only its result is put right (color_scheme.dart:1824-1826, 1997-2005).
// Not the same as counting the colors as they are.
static QRgb withRedAndBlueSwapped(QRgb color)
{
    return qRgba(qBlue(color), qGreen(color), qRed(color), qAlpha(color));
}

// _imageProviderToScaled (color_scheme.dart:1940-1976)
QList<QRgb> imageSeedPixels(const QImage &image)
{
    if (image.isNull())
        return {};
    // the bytes of the source have premultiplied alpha (toByteData() without a format, :1929)
    const QImage source = image.convertToFormat(image.hasAlphaChannel()
                                                        ? QImage::Format_ARGB32_Premultiplied
                                                        : QImage::Format_RGB32);

    constexpr double maxDimension = 112.0; // :1941
    const int width = source.width();
    const int height = source.height();
    double paintWidth = width;
    double paintHeight = height;
    if (width > maxDimension || height > maxDimension) { // :1961-1965
        paintWidth = width > height ? maxDimension : (maxDimension / height) * width;
        paintHeight = height > width ? maxDimension : (maxDimension / width) * height;
    }
    // Cut off, not rounded (:1976). The source fails for an image that is more than 112 times as
    // long as it is wide, whose scaled one has no row; here it keeps one.
    const int scaledWidth = std::max(1, int(paintWidth));
    const int scaledHeight = std::max(1, int(paintHeight));

    // FilterQuality.none (:1972): the pixel of the image at the center of the scaled one. Where
    // the center is between two of them, for every pixel of an image of 224 by 224, it is the
    // one before; and it is computed with single precision, which decides what is between two.
    // So does the original's software renderer: compared with it for 1609 sizes. Its renderers
    // for graphics cards take the one or the other neighbor there.
    const auto sourceIndex = [](int index, int size, double paintSize) {
        const float step = 1.0f / (float(paintSize) / float(size));
        const float center = (float(index) + 0.5f) * step;
        return std::min(size - 1, int(std::ceil(center)) - 1);
    };
    QImage scaled(scaledWidth, scaledHeight, source.format());
    for (int y = 0; y < scaledHeight; ++y) {
        const auto *from = reinterpret_cast<const QRgb *>(
                source.constScanLine(sourceIndex(y, height, paintHeight)));
        auto *to = reinterpret_cast<QRgb *>(scaled.scanLine(y));
        for (int x = 0; x < scaledWidth; ++x)
            to[x] = from[sourceIndex(x, width, paintWidth)];
    }

    // The source's decoder gives sRGB whatever profile the file has; Qt's leaves that to the app.
    // Of the few pixels, as scaling takes them as they are.
    const QColorSpace colorSpace = source.colorSpace();
    if (colorSpace.isValid() && colorSpace.colorModel() == QColorSpace::ColorModel::Rgb
        && colorSpace != QColorSpace(QColorSpace::SRgb)) {
        scaled.setColorSpace(colorSpace);
        scaled.convertToColorSpace(QColorSpace::SRgb, source.format());
    }

    QList<QRgb> pixels;
    pixels.reserve(qsizetype(scaledWidth) * scaledHeight);
    for (int y = 0; y < scaledHeight; ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(scaled.constScanLine(y));
        for (int x = 0; x < scaledWidth; ++x)
            pixels.append(withRedAndBlueSwapped(line[x]));
    }
    return pixels;
}

QColor imageSeedColor(const QImage &image, const QColor &fallbackColor)
{
    const QList<QRgb> pixels = imageSeedPixels(image);
    if (pixels.isEmpty())
        return fallbackColor;
    QList<ColorCount> colors = quantizeCelebi(pixels, 128); // color_scheme.dart:1931-1933
    for (ColorCount &entry : colors) // color_scheme.dart:1824-1826
        entry.color = withRedAndBlueSwapped(entry.color);
    const std::optional<QRgb> seed = bestSeedColor(colors);
    return seed ? QColor::fromRgb(*seed) : fallbackColor;
}

} // namespace Material3
