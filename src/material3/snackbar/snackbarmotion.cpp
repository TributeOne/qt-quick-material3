// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0) and the Flutter
// framework, see snackbarmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "snackbarmotion.h"

#include <QtCore/QtGlobal>

namespace Material3 {

SnackBarMotion::SnackBarMotion(QObject *parent) : QObject(parent) { }

qreal SnackBarMotion::heightFactor(qreal progress, bool floating, bool reverseCurve)
{
    // A curved animation is its parent's value at both ends, whatever the curve
    // (flutter 3.41.7: animation/animations.dart:442)
    if (!(progress > 0.0))
        return 0.0;
    if (progress >= 1.0)
        return 1.0;
    if (!floating)
        return heightCurve.transform(progress); // snack_bar.dart:596, 890
    // Threshold(0.0) (snack_bar.dart:608): 1 from 0 on (flutter 3.41.7:
    // animation/curves.dart:280-284)
    if (reverseCurve)
        return 1.0;
    return floatingHeightCurve.transform(progress); // snack_bar.dart:607, 881
}

qreal SnackBarMotion::opacity(qreal progress, bool floating)
{
    if (!floating)
        return 1.0; // snack_bar.dart:888-895
    // Interval (flutter 3.41.7: animation/curves.dart:177-187) around the curve
    // (snack_bar.dart:598, 879)
    const qreal t = qBound(0.0, (progress - fadeBegin) / (fadeEnd - fadeBegin), 1.0);
    if (t == 0.0 || t == 1.0)
        return t;
    return fadeCurve.transform(t);
}

} // namespace Material3
