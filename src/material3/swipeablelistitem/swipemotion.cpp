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
    return PointerVelocity::fling(velocity);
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
                                      qreal fullWidth, int mode, qreal devicePixelRatio)
{
    const qsizetype count = widths.size();
    // The content's place on whole device pixels, where the layout is laid out (see the header)
    const qreal ratio = devicePixelRatio > 0.0 ? devicePixelRatio : 1.0;
    const auto onPixel = [ratio](qreal value) { return std::round(value * ratio) / ratio; };
    revealed = onPixel(revealed);
    QList<qreal> places;
    places.reserve(count * 3);
    const qreal intrinsic =
            intrinsicWidth(widths, leftMargins, rightMargins, leftPadding, rightPadding);
    if (count == 0 || intrinsic <= 0.0)
        return places;

    // RL:129-132: the full swipe's growth starts past the open place and its overshoot, E
    const qreal zoneEnd = intrinsic + maxSwipeOvershoot;
    const bool beyond = mode != Disabled && fullWidth > intrinsic && revealed > zoneEnd;
    const qreal share = revealed / intrinsic;
    // the margins and the paddings: the share, at most 1 (RL:140-173)
    const qreal marginShare = beyond ? 1.0 : std::min(share, 1.0);
    // The original's progress is (revealed - intrinsic) / (fullWidth - intrinsic) from the
    // children's own widths (RL:255-261, 420-427), so at E its places jump from the share's to
    // those 16 further on that measure. Here the growth starts at E, from the places the share
    // gives there (docs/components.md, "Full swipe from the zone's end"): the progress from E to
    // the full width. A content not wider than E is at the full swipe as soon as the growth starts,
    // as the original's progress is 1 there.
    const qreal progress = !beyond ? 0.0
            : fullWidth > zoneEnd
            ? std::clamp((revealed - zoneEnd) / (fullWidth - zoneEnd), 0.0, 1.0)
            : 1.0;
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

    // The children's widths at E as the share lays them out there (RL:328-341): max(6,
    // width * share), the last child to the content less the room after it, so it also takes
    // what the margins, at their own width beyond the open place, leave of the share
    const qreal zoneShare = zoneEnd / intrinsic;
    QList<qreal> atZoneEnd;
    qreal zoneUsed = leftPadding + rightPadding;
    for (qsizetype i = 0; i < count; ++i) {
        atZoneEnd << std::max(minChildWidth, widths.at(i) * zoneShare);
        zoneUsed += leftMargins.value(i) + rightMargins.value(i)
                + (i < count - 1 ? atZoneEnd.last() : 0.0);
    }
    atZoneEnd.last() = std::max(atZoneEnd.last(), zoneEnd - zoneUsed);

    // The children's widths and the opacities of their icons
    QList<qreal> shown;
    QList<qreal> icons;
    for (qsizetype i = 0; i < count; ++i) {
        if (!beyond) {
            // RL:328-341
            shown << std::max(minChildWidth, widths.at(i) * share);
            icons << iconShare;
        } else if (i == primaryIndex) {
            // from its width at E to the rest (RL:289-309)
            shown << lerp(atZoneEnd.at(i), rest, progress);
            icons << 1.0;
        } else {
            // from its width at E to the smallest, its icon from 1 to 0 (RL:275-286)
            shown << lerp(atZoneEnd.at(i), minChildWidth, progress);
            icons << 1.0 - progress;
        }
    }

    // The rooms before each child and after the last one, unscaled: a padding or a margin
    // with the margin beside it
    QList<qreal> rooms;
    for (qsizetype i = 0; i <= count; ++i) {
        const qreal before = i == 0 ? leftPadding : rightMargins.value(i - 1);
        const qreal after = i == count ? rightPadding : leftMargins.value(i);
        rooms << before + after;
    }
    // A child's left edge as the original's sizes put it, unrounded: at the share given,
    // up to the open place and its overshoot; beyond, at this place
    const auto leftAt = [&](qsizetype child, qreal at) {
        const qreal scale = beyond ? 1.0 : std::min(at, 1.0);
        qreal sum = 0.0;
        for (qsizetype i = 0; i < child; ++i)
            sum += rooms.at(i) * scale
                    + (beyond ? shown.at(i) : std::max(minChildWidth, widths.at(i) * at));
        return sum + rooms.at(child) * scale;
    };
    // The share at which a child's unrounded left edge is at the given place (the edge grows
    // with the share)
    const auto shareAt = [&](qsizetype child, qreal place) {
        qreal low = 0.0;
        qreal high = 2.0 * share + 2.0;
        for (int step = 0; step < 64; ++step) {
            const qreal middle = (low + high) / 2.0;
            (leftAt(child, middle) < place ? low : high) = middle;
        }
        return (low + high) / 2.0;
    };

    // On whole device pixels (see the header). A child's left edge is its unrounded edge,
    // rounded. The room before it is its own size at the share at which that edge is there,
    // rounded: it grows only where the edge does, by a device pixel at most, and the right
    // edge of the child before it, the room before the left edge, goes back nowhere. The last
    // child ends before the room after it, which is its own size at the content's place,
    // rounded, and the strip ends at the content; where the children are at their smallest
    // (6), no child ends before its unrounded right edge, rounded, as the original's strip is
    // then wider than the content.
    QList<qreal> lefts;
    QList<qreal> roomsBefore;
    for (qsizetype i = 0; i < count; ++i) {
        const qreal left = onPixel(leftAt(i, share));
        const qreal scale = beyond || rooms.at(i) == 0.0 ? 1.0
                                                         : std::min(shareAt(i, left), 1.0);
        lefts << left;
        roomsBefore << onPixel(rooms.at(i) * scale);
    }
    for (qsizetype i = 0; i < count; ++i) {
        const qreal right = i < count - 1
                ? lefts.at(i + 1) - roomsBefore.at(i + 1)
                : std::max(revealed - onPixel(rooms.at(count) * marginShare),
                           onPixel(leftAt(i, share) + shown.at(i)));
        places << lefts.at(i) << right - lefts.at(i) << icons.at(i);
    }
    return places;
}

} // namespace Material3
