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
//     ViewConfiguration.java, VelocityTracker.java)
// Copyright (C) 2012 The Android Open Source Project (android frameworks/native:
//     VelocityTracker.cpp, VelocityTracker.h)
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

void SwipeVelocity::press(qint64 milliseconds, double position)
{
    // ACTION_DOWN: clear() before the movement (VT:284-288)
    m_movements.clear();
    m_last.reset();
    add(milliseconds, position);
}

void SwipeVelocity::move(qint64 milliseconds, double position)
{
    add(milliseconds, position);
}

void SwipeVelocity::add(qint64 milliseconds, double position)
{
    // stopped for too long: all state goes (VT:249-257)
    if (m_last && milliseconds - *m_last > stoppedTime)
        m_movements.clear();
    m_last = milliseconds;
    // AccumulatingVelocityTrackerStrategy::addMovement (VT:394-419)
    if (!m_movements.isEmpty() && m_movements.constLast().time == milliseconds)
        m_movements.removeLast();
    m_movements.append({ milliseconds, position });
    if (m_movements.size() > historySize)
        m_movements.removeFirst();
    while (milliseconds - m_movements.constFirst().time > horizon)
        m_movements.removeFirst();
}

double SwipeVelocity::release(qint64 milliseconds) const
{
    // ACTION_UP (VT:309-330): no movement; stopped beyond 40 ms, no velocity
    if (!m_last || milliseconds - *m_last > stoppedTime)
        return 0.0;
    return velocity().value_or(0.0);
}

std::optional<double> SwipeVelocity::velocity() const
{
    // LeastSquaresVelocityTrackerStrategy::getVelocity (VT:648-671)
    const qsizetype count = m_movements.size();
    if (count < 2)
        return std::nullopt;
    const qint64 newest = m_movements.constLast().time;
    if (count == 2) {
        // degree 1: the least-squares line through the two, solveLeastSquares (VT:482-596),
        // which finds no solution when the times' column is below 0.000001 after the
        // Gram-Schmidt step (VT:519-523): never for two different whole milliseconds
        const double dt = (newest - m_movements.constFirst().time) / 1000.0;
        return (m_movements.constLast().position - m_movements.constFirst().position) / dt;
    }
    // solveUnweightedLeastSquaresDeg2 (VT:603-646): y = a x^2 + b x + c with x the age, negative
    double sxi = 0, sxiyi = 0, syi = 0, sxi2 = 0, sxi3 = 0, sxi2yi = 0, sxi4 = 0;
    for (const Movement &movement : m_movements) {
        const double xi = -(newest - movement.time) / 1000.0;
        const double yi = movement.position;
        const double xi2 = xi * xi;
        const double xi3 = xi2 * xi;
        const double xi4 = xi3 * xi;
        sxi += xi;
        sxi2 += xi2;
        sxiyi += xi * yi;
        sxi2yi += xi2 * yi;
        syi += yi;
        sxi3 += xi3;
        sxi4 += xi4;
    }
    const double n = double(count);
    const double Sxx = sxi2 - sxi * sxi / n;
    const double Sxy = sxiyi - sxi * syi / n;
    const double Sxx2 = sxi3 - sxi * sxi2 / n;
    const double Sx2y = sxi2yi - sxi2 * syi / n;
    const double Sx2x2 = sxi4 - sxi2 * sxi2 / n;
    const double denominator = Sxx * Sx2x2 - Sxx2 * Sxx2;
    if (denominator == 0.0)
        return std::nullopt;
    return (Sxy * Sx2x2 - Sx2y * Sxx2) / denominator;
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
