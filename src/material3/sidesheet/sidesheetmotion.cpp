// SPDX-License-Identifier: BSD-3-Clause
// Derived from material-components-android 1.14.0, AndroidX customview 1.2.0 and the Android
// framework, see sidesheetmotion.h.
// Copyright (C) 2022 The Android Open Source Project. Copyright 2018 The Android Open Source
// Project. Copyright (C) 2006 The Android Open Source Project.
// Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration
// and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references as in sidesheetmotion.h.

#include "sidesheetmotion.h"

#include "motion/curves.h"

#include <QtCore/QtGlobal>

#include <cmath>

namespace Material3 {

SideSheetMotion::SideSheetMotion(QObject *parent) : QObject(parent) { }

// clampMag (VDH:1558-1563)
qreal SideSheetMotion::clampVelocity(qreal velocity)
{
    const qreal magnitude = std::abs(velocity);
    if (magnitude < minFlingVelocity)
        return 0.0;
    if (magnitude > maxFlingVelocity)
        return velocity > 0 ? maxFlingVelocity : -maxFlingVelocity;
    return velocity;
}

// calculateTargetStateOnViewReleased (SS/SideSheetBehavior.java:855-885) with the right
// sheet's delegate (SS/RightSheetDelegate.java:62-79, 138-140). The progress stands for the
// sheet's left: past the middle between expanded and hidden is a progress below 0.5, nearer
// to expanded one above it.
bool SideSheetMotion::expandsOnRelease(qreal progress, qreal hideVelocity, qreal verticalVelocity,
                                       qreal edgeDistance)
{
    // isSwipeSignificant (SS/SheetUtils.java:32-34): mostly horizontal
    const bool horizontal = std::abs(hideVelocity) > std::abs(verticalVelocity);
    // toward the outside of the parent (SS/SideSheetBehavior.java:859-860)
    if (hideVelocity < 0)
        return true;
    // shouldHide (SS/RightSheetDelegate.java:138-140, SS/SideSheetBehavior.java:89, 91)
    if (std::abs(edgeDistance + hideVelocity * hideFriction) > hideThreshold) {
        // SS/SideSheetBehavior.java:862-870
        if ((horizontal && std::abs(hideVelocity) > significantVelocity) || progress < 0.5)
            return false;
        return true;
    }
    // the velocity 0 or mostly vertical: the nearer one, hidden at the same distance
    // (SS/SideSheetBehavior.java:871-880)
    if (hideVelocity == 0 || !horizontal)
        return 1.0 - progress < progress;
    return false; // SS/SideSheetBehavior.java:881-884
}

// computeAxisDuration without a velocity (VDH:748-768): the int cast of Java truncates
int SideSheetMotion::slideDuration(qreal distance, qreal range)
{
    if (distance == 0 || !(range > 0))
        return 0;
    const int duration = int((std::abs(distance) / range + 1.0) * baseSettleDuration);
    return qMin(duration, maxSettleDuration);
}

// The int clampMag of computeSettleDuration (VDH:728-729, 780-785) of a velocity that
// settleCapturedViewAt casts to int (VDH:655-657)
static int clampedWholeVelocity(qreal velocity)
{
    const int value = int(velocity);
    const int magnitude = std::abs(value);
    if (magnitude < int(SideSheetMotion::minFlingVelocity))
        return 0;
    if (magnitude > int(SideSheetMotion::maxFlingVelocity))
        return value > 0 ? int(SideSheetMotion::maxFlingVelocity)
                         : -int(SideSheetMotion::maxFlingVelocity);
    return value;
}

// distanceInfluenceForSnapDuration (VDH:804-808)
static double distanceInfluenceForSnapDuration(double f)
{
    f -= 0.5;
    f *= 0.3 * M_PI / 2.0;
    return std::sin(f);
}

// computeSettleDuration with dy 0 (VDH:727-746) and computeAxisDuration of the x axis
// (VDH:748-768). Java's Math.round of a positive number is floor(x + 0.5).
int SideSheetMotion::settleDuration(qreal distance, qreal range, qreal parentWidth,
                                    qreal velocityX, qreal velocityY)
{
    const int xvel = clampedWholeVelocity(velocityX);
    const int yvel = clampedWholeVelocity(velocityY);
    if (distance == 0)
        return 0;
    if (xvel == 0)
        return slideDuration(distance, range);
    const double xweight = double(std::abs(xvel)) / (std::abs(xvel) + std::abs(yvel));
    const int width = int(parentWidth);
    const int halfWidth = width / 2;
    const double distanceRatio = width > 0 ? qMin(1.0, std::abs(distance) / width) : 1.0;
    const double snapDistance =
            halfWidth + halfWidth * distanceInfluenceForSnapDuration(distanceRatio);
    const int xduration = qMin(
            4 * int(std::floor(1000.0 * std::abs(snapDistance / xvel) + 0.5)), maxSettleDuration);
    return int(xduration * xweight);
}

qreal SideSheetMotion::curveValue(int curve, qreal t)
{
    t = qBound(0.0, t, 1.0);
    if (curve == EmphasizedCurve)
        return Curves::easeInOutCubicEmphasized.transform(t);
    // sInterpolator (VDH:341-346)
    t -= 1.0;
    return t * t * t * t * t + 1.0;
}

} // namespace Material3
