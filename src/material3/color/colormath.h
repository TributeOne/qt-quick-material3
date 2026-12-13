// SPDX-License-Identifier: BSD-3-Clause
// Derived from the engine of Flutter 3.47.9 (https://github.com/flutter/flutter): functions
// of its class Color (engine/src/flutter/lib/ui/painting.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtGui/QColor>

namespace Material3 {

// Color.withOpacity, which keeps 8 bits of the opacity (flutter 3.47.9:
// engine/src/flutter/lib/ui/painting.dart:345-348)
QColor withOpacity(QColor color, double opacity);

// Color.alphaBlend over an opaque background (flutter 3.47.9:
// engine/src/flutter/lib/ui/painting.dart:468-484)
QColor blendOver(const QColor &color, const QColor &background);

// Color.lerp (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:424-456): each
// component on its own, not premultiplied, kept in [0, 1]
QColor mixColors(const QColor &a, const QColor &b, double share);

} // namespace Material3
