// SPDX-License-Identifier: BSD-3-Clause
// Derived from material-components-android 1.14.0, AndroidX customview 1.2.0 and the Android
// framework, see swipemotion.h.
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemLayout.java,
//     ListItemRevealLayout.java, ListItemCardView.java, SwipeableListItem.java,
//     RevealableListItem.java, res/values/dimens.xml)
// Copyright (C) 2015 The Android Open Source Project (mdc-android: animation/AnimationUtils.java)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2006 The Android Open Source Project (android frameworks/base:
//     ViewConfiguration.java)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).

#include "swipemotion.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

// AnimationUtils.lerp(start, end, fraction), not clamped (mdc-android:
// lib/java/com/google/android/material/animation/AnimationUtils.java:46-48)
static double lerp(double a, double b, double t)
{
    return a + (b - a) * t;
}

SwipeMotion::SwipeMotion(QObject *parent) : QObject(parent) { }

QList<qreal> SwipeMotion::settlingCurve()
{
    return { settlingCurveX1, settlingCurveY1, settlingCurveX2, settlingCurveY2, 1.0, 1.0 };
}

qreal SwipeMotion::flingVelocity(qreal velocity)
{
    const qreal magnitude = std::abs(velocity);
    if (magnitude < minFlingVelocity)
        return 0.0;
    if (magnitude > maxFlingVelocity)
        return velocity > 0.0 ? maxFlingVelocity : -maxFlingVelocity;
    return velocity;
}

int SwipeMotion::releaseState(qreal offset, qreal velocity, qreal openOffset,
                              qreal primaryOffset, int mode, int lastStableState)
{
    const bool primary = mode != Disabled;
    const bool direct = mode == Direct;
    // LIL:505-510
    if (velocity > significantVelocity) {
        if (!primary || (lastStableState == Closed && !direct))
            return Open;
        return SwipePrimaryAction;
    }
    // LIL:513-518
    if (velocity < -significantVelocity) {
        if (!direct && lastStableState == SwipePrimaryAction)
            return Open;
        return Closed;
    }
    // LIL:522-525
    if (primary && std::abs(offset - primaryOffset) < std::abs(offset - openOffset))
        return SwipePrimaryAction;
    // LIL:529-541
    const bool toPrimary = primary && direct;
    const qreal target = toPrimary ? primaryOffset : openOffset;
    if (std::abs(offset - target) < std::abs(offset))
        return toPrimary ? SwipePrimaryAction : Open;
    return Closed; // LIL:543
}

int SwipeMotion::settleDuration(qreal distance, qreal dragRange)
{
    // computeAxisDuration (VDH:748-768)
    if (distance == 0.0)
        return 0;
    if (dragRange <= 0.0)
        return maxSettleDuration;
    const int duration = int((std::abs(distance) / dragRange + 1.0) * baseSettleDuration);
    return std::min(duration, maxSettleDuration);
}

qreal SwipeMotion::contentOpacity(qreal offset, qreal openOffset, qreal primaryOffset)
{
    if (offset == 0.0)
        return 1.0; // LIL:763-766
    // LIL:770-773
    const qreal threshold =
            openOffset != primaryOffset ? (openOffset + primaryOffset) / 2.0 : primaryOffset / 2.0;
    if (primaryOffset == threshold)
        return 1.0;
    return lerp(1.0, 0.0, (offset - threshold) / (primaryOffset - threshold));
}

qreal SwipeMotion::intrinsicWidth(const QList<qreal> &widths, const QList<qreal> &leftMargins,
                                  const QList<qreal> &rightMargins, qreal leftPadding,
                                  qreal rightPadding)
{
    qreal sum = leftPadding + rightPadding;
    for (qsizetype i = 0; i < widths.size(); ++i)
        sum += widths.at(i) + leftMargins.value(i) + rightMargins.value(i);
    return sum;
}

QList<qreal> SwipeMotion::childPlaces(const QList<qreal> &widths, const QList<qreal> &leftMargins,
                                      const QList<qreal> &rightMargins, qreal leftPadding,
                                      qreal rightPadding, int primaryIndex, qreal revealed,
                                      qreal fullWidth, int mode)
{
    const qsizetype count = widths.size();
    QList<qreal> places;
    places.reserve(count * 3);
    const qreal intrinsic =
            intrinsicWidth(widths, leftMargins, rightMargins, leftPadding, rightPadding);
    if (count == 0 || intrinsic <= 0.0)
        return places;

    // RL:129-132
    const bool beyond = mode != Disabled && fullWidth > intrinsic
            && revealed > intrinsic + maxSwipeOvershoot;
    const qreal share = revealed / intrinsic;
    // the margins and the paddings: the share, at most 1 (RL:140-173)
    const qreal marginShare = beyond ? 1.0 : std::min(share, 1.0);
    // RL:255-261, 420-427
    const qreal progress =
            beyond ? std::clamp((revealed - intrinsic) / (fullWidth - intrinsic), 0.0, 1.0)
                   : 0.0;
    // RL:315-321 with AnimationUtils.lerp(0, 255, intrinsic / 4, intrinsic / 2, revealed),
    // which clamps (AnimationUtils.java:62-72)
    const qreal iconShare = std::clamp((revealed - intrinsic / 4.0) / (intrinsic / 4.0), 0.0, 1.0);

    // The width the primary child grows to: what the others leave of the full width at their
    // smallest (RL:289-309)
    qreal rest = fullWidth - leftPadding - rightPadding;
    for (qsizetype i = 0; i < count; ++i) {
        rest -= leftMargins.value(i) + rightMargins.value(i);
        if (i != primaryIndex)
            rest -= minChildWidth;
    }

    qreal x = leftPadding * marginShare;
    for (qsizetype i = 0; i < count; ++i) {
        const qreal width = widths.at(i);
        qreal shown;
        qreal icon;
        if (!beyond) {
            // RL:328-341
            shown = std::max(minChildWidth, std::floor(width * share));
            icon = iconShare;
        } else if (i == primaryIndex) {
            shown = lerp(width, rest, progress);
            icon = 1.0;
        } else {
            // RL:275-286
            shown = lerp(std::max(width, minChildWidth), minChildWidth, progress);
            icon = 1.0 - progress;
        }
        x += leftMargins.value(i) * marginShare;
        places << x << shown << icon;
        x += shown + rightMargins.value(i) * marginShare;
    }
    return places;
}

} // namespace Material3
