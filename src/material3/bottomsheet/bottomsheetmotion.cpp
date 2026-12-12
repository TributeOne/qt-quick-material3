// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0) and the Flutter
// framework, see bottomsheetmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "bottomsheetmotion.h"

#include <QtCore/QtGlobal>

namespace Material3 {

BottomSheetMotion::BottomSheetMotion(QObject *parent) : QObject(parent) { }

qreal BottomSheetMotion::value(qreal progress, qreal split)
{
    // A curved animation is its parent's value at both ends, whatever the curve
    // (flutter 3.47.9: animation/animations.dart:449-465); the controller's value stays
    // within its bounds
    if (!(progress > 0.0))
        return 0.0;
    if (progress >= 1.0)
        return 1.0;
    // Split with beginCurve linear (flutter 3.47.9: animation/curves.dart:238-258)
    split = qBound(0.0, split, 1.0);
    if (progress <= split)
        return progress;
    const qreal curveProgress = (progress - split) / (1.0 - split);
    return split + (1.0 - split) * curve.transform(curveProgress);
}

qreal BottomSheetMotion::barrierShare(qreal progress)
{
    // CurveTween(curve: barrierCurve) over the route animation (bottom_sheet.dart:1264-1270)
    return barrierCurve.transform(qBound(0.0, progress, 1.0));
}

bool BottomSheetMotion::closesOnRelease(qreal progress, qreal velocity)
{
    // A velocity above the fling velocity is downward, and its fling velocity
    // -dy / height is below 0, so it closes (bottom_sheet.dart:330-337)
    if (velocity > minFlingVelocity)
        return true;
    return progress < closeProgressThreshold; // bottom_sheet.dart:338-345
}

// Rounded to whole milliseconds, which is what a Qt Quick animation takes (the source
// rounds to microseconds, dart:core Duration.operator*): a progress that a drag left a
// hair below a round share would otherwise lose a millisecond to the truncation of the
// animation's integer duration
int BottomSheetMotion::forwardDuration(qreal progress)
{
    return qRound(enterDuration * (1.0 - qBound(0.0, progress, 1.0)));
}

int BottomSheetMotion::reverseDuration(qreal progress)
{
    return qRound(exitDuration * qBound(0.0, progress, 1.0));
}

} // namespace Material3
