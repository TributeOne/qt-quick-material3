// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the seed color that ColorScheme.fromImageProvider takes
// from an image (color_scheme.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtGui/QColor>
#include <QtGui/QImage>
#include <QtCore/QList>

namespace Material3 {

// The color of an image to compute a color scheme from: the baseColor of
// ColorScheme.fromImageProvider (color_scheme.dart:1822-1830), for ColorScheme::fromSeed() or
// Theme.colorSchemeSeed. Where no color of the image suits a scheme, because it is grey, that is
// fallbackColor; its default is the one of the source, Google's blue (material_color_utilities
// 0.13.0: lib/score/score.dart:70). An invalid or a transparent one tells such an image apart.
// An image without pixels gives fallbackColor too.
//
// May be called from any thread, and takes some milliseconds in a release build: an app calls it
// away from the GUI thread, or lets the QML type ImageSeed do that.
QColor imageSeedColor(const QImage &image,
                      const QColor &fallbackColor = QColor(0x42, 0x85, 0xF4));

// Not for apps: the pixels the colors are counted in, the image scaled to at most 112 pixels in
// each direction. Red and blue are in each other's place, as the source reads them
// (imageseedcolor.cpp).
QList<QRgb> imageSeedPixels(const QImage &image);

} // namespace Material3
