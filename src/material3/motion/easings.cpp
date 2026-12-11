// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// easings.h: Cubic::transform is the framework's Cubic.transform (animation/curves.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "easings.h"

#include <cmath>

namespace Material3 {

// flutter: animation/curves.dart:396
static constexpr double cubicErrorBound = 0.001;

// One coordinate of the curve at the parameter m, for the control values first and second
// (flutter: animation/curves.dart:398-400)
static double evaluateCubic(double first, double second, double m)
{
    return 3 * first * (1 - m) * (1 - m) * m + 3 * second * (1 - m) * m * m + m * m * m;
}

// The source searches the parameter whose x is t by bisection and stops as soon as x is
// closer to t than the error bound; the result is y there, not the exact value of the curve
// (flutter: animation/curves.dart:403-427, and 92-96 for the two ends). A program that
// animates with this function takes the same steps as the original. Not a number stays
// not a number; the source throws there.
double Cubic::transform(double t) const
{
    if (std::isnan(t))
        return t;
    if (t <= 0.0)
        return 0.0;
    if (t >= 1.0)
        return 1.0;
    double start = 0.0;
    double end = 1.0;
    while (true) {
        const double midpoint = (start + end) / 2;
        const double estimate = evaluateCubic(a, c, midpoint);
        if (std::abs(t - estimate) < cubicErrorBound)
            return evaluateCubic(b, d, midpoint);
        if (estimate < t)
            start = midpoint;
        else
            end = midpoint;
    }
}

} // namespace Material3
