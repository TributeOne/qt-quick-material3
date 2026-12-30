// SPDX-License-Identifier: BSD-3-Clause
// Derived from Google's material-color-utilities, the Dart package material_color_utilities
// 0.13.0 (https://github.com/material-foundation/material-color-utilities): its Score
// (lib/score/score.dart) and what that needs of lib/hct and lib/utils, rewritten in C++.
// Copyright 2021 Google LLC. Used under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "colorquantizer.h"

#include <QtGui/QRgb>
#include <QtCore/QList>

#include <optional>

namespace Material3 {

// The color of an image that suits a color scheme best, and nothing an app uses: the first one
// of the source's Score.score() with desired: 1, as ColorScheme.fromImageProvider asks for it
// (color_scheme.dart:1829). No value where none of the colors suits, because all of them are
// next to grey or rare; the source returns its fallbackColorARGB there.
//
// Ported from Dart: upstream's C++ takes the colors in a std::map, sorted, and the order they
// come in is the source's answer to two that score the same. The hue and the chroma are ported
// as well: upstream's C++ (third_party/) begins with other constants for the light the colors
// are seen in and gives hues up to 0.007 degrees away, enough to count a color among those of
// the next degree.
std::optional<QRgb> bestSeedColor(const QList<ColorCount> &colors);

} // namespace Material3
