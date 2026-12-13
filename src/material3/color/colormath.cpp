// SPDX-License-Identifier: BSD-3-Clause
// Derived from the engine of Flutter 3.47.9 (https://github.com/flutter/flutter): functions
// of its class Color (engine/src/flutter/lib/ui/painting.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "colormath.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

QColor withOpacity(QColor color, double opacity)
{
    color.setAlpha(int(std::round(255.0 * opacity)));
    return color;
}

QColor blendOver(const QColor &color, const QColor &background)
{
    if (color.alpha() == 255)
        return color;
    const float alpha = color.alphaF();
    const auto channel = [alpha](float a, float b) { return alpha * a + (1.0f - alpha) * b; };
    return QColor::fromRgbF(channel(color.redF(), background.redF()),
                            channel(color.greenF(), background.greenF()),
                            channel(color.blueF(), background.blueF()));
}

QColor mixColors(const QColor &a, const QColor &b, double share)
{
    if (share == 0.0)
        return a;
    if (share == 1.0)
        return b;
    const auto channel = [share](double from, double to) {
        return float(std::clamp(from + (to - from) * share, 0.0, 1.0));
    };
    return QColor::fromRgbF(channel(a.redF(), b.redF()), channel(a.greenF(), b.greenF()),
                            channel(a.blueF(), b.blueF()), channel(a.alphaF(), b.alphaF()));
}

} // namespace Material3
