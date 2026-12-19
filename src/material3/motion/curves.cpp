// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see curves.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "curves.h"

namespace Material3 {

// ThreePointCubic.transformInternal (flutter: animation/curves.dart:503-528), behind
// Curve.transform, which gives 0 and 1 as they are (curves.dart:93-95)
double ThreePointCubic::transform(double t) const
{
    if (t == 0.0 || t == 1.0)
        return t;
    const bool firstCurve = t < midpoint.x();
    const double scaleX = firstCurve ? midpoint.x() : 1.0 - midpoint.x();
    const double scaleY = firstCurve ? midpoint.y() : 1.0 - midpoint.y();
    const double scaledT = (t - (firstCurve ? 0.0 : midpoint.x())) / scaleX;
    if (firstCurve) {
        const Cubic curve { a1.x() / scaleX, a1.y() / scaleY, b1.x() / scaleX, b1.y() / scaleY };
        return curve.transform(scaledT) * scaleY;
    }
    const Cubic curve { (a2.x() - midpoint.x()) / scaleX, (a2.y() - midpoint.y()) / scaleY,
                        (b2.x() - midpoint.x()) / scaleX, (b2.y() - midpoint.y()) / scaleY };
    return curve.transform(scaledT) * scaleY + midpoint.y();
}

} // namespace Material3
