// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see tabmotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "tabmotion.h"

#include <QtCore/QtMath>

#include <algorithm>
#include <cmath>

namespace Material3 {

static double lerp(double from, double to, double share)
{
    return from + (to - from) * share;
}

static TabSpan lerp(const TabSpan &from, const TabSpan &to, double share)
{
    return { lerp(from.left, to.left, share), lerp(from.right, to.right, share) };
}

// The whole number, kept among the tabs
static int tabAt(double value, qsizetype count)
{
    return int(std::clamp(value, 0.0, double(count - 1)));
}

// decelerateInterpolation() and accelerateInterpolation(), ease out and ease in sine
// (:691-699)
static double decelerate(double fraction)
{
    return std::sin(fraction * M_PI / 2.0);
}

static double accelerate(double fraction)
{
    return 1.0 - std::cos(fraction * M_PI / 2.0);
}

double TabMotion::valueAt(double from, double to, double milliseconds)
{
    if (milliseconds <= 0.0)
        return from;
    if (milliseconds >= duration)
        return to;
    return lerp(from, to, curve.transform(milliseconds / duration));
}

TabSpan TabMotion::labelIndicator(const TabSpan &label)
{
    if (label.width() >= minimumIndicatorWidth)
        return label;
    return { label.center() - minimumIndicatorWidth / 2.0,
             label.center() + minimumIndicatorWidth / 2.0 };
}

TabSpan TabMotion::linearIndicator(const QList<TabSpan> &rests, const TabPosition &at)
{
    if (rests.isEmpty())
        return {};
    const bool up = at.index > at.value;
    const int from = tabAt(up ? std::floor(at.value) : std::ceil(at.value), rests.size());
    const int to = tabAt(up ? from + 1 : from - 1, rests.size());
    return lerp(rests.at(from), rests.at(to), std::abs(at.value - from));
}

// The source returns early for an animation that is completed (:725-727) and for a whole way
// (:742-744). The value is then that of the tab, and the rest of the function gives the same.
TabSpan TabMotion::elasticIndicator(const QList<TabSpan> &rests, const TabPosition &at,
                                    bool mirrored)
{
    if (rests.isEmpty())
        return {};
    const double left = std::abs(at.index - at.value);
    const bool runs = at.indexIsChanging && left != 0.0;
    // :706-717
    const int to = tabAt(runs             ? at.index
                                 : mirrored ? std::floor(at.value)
                                            : std::ceil(at.value),
                         rests.size());
    const int from = tabAt(runs ? at.previousIndex : mirrored ? to + 1 : to - 1, rests.size());
    const TabSpan &toRest = rests.at(to);
    const TabSpan &fromRest = rests.at(from);

    // tabChangeProgress (:729-739)
    double progress = left;
    if (at.indexIsChanging) {
        const int tabs = std::abs(at.index - at.previousIndex);
        progress = 1.0 - std::clamp(tabs != 0 ? left / tabs : left, 0.0, 1.0);
    }
    if (progress == 1.0)
        return lerp(fromRest, toRest, std::abs(at.value - from));

    // isMovingRight (:748-751)
    const bool up = at.indexIsChanging ? at.index > at.value : at.value > at.index;
    const bool down = at.indexIsChanging ? at.value > at.index : at.index > at.value;
    const bool right = mirrored ? down : up;
    const double leftShare = right ? accelerate(progress) : decelerate(progress);
    const double rightShare = right ? decelerate(progress) : accelerate(progress);

    // A dragged value goes from the chosen tab, which lies right of the other one when the
    // value moves left (:765-778)
    const bool swap = !at.indexIsChanging && !right;
    const TabSpan &begin = swap ? toRest : fromRest;
    const TabSpan &end = swap ? fromRest : toRest;
    return { lerp(begin.left, end.left, leftShare), lerp(begin.right, end.right, rightShare) };
}

double TabMotion::selectedShare(int tab, const TabPosition &at)
{
    if (at.indexIsChanging && at.index != at.previousIndex) {
        // _indexChangeProgress(): what is left of the way (:437-450), the share of the
        // unselected color in the chosen tab and of the selected one in the tab before
        const double left = std::abs(at.value - at.index) / std::abs(at.index - at.previousIndex);
        if (tab == at.index)
            return 1.0 - left;
        return tab == at.previousIndex ? left : 0.0;
    }
    // The chosen tab and its two neighbors (_DragAnimation and its ReverseAnimation, :845-854,
    // 2111-2144)
    if (std::abs(tab - at.index) > 1)
        return 0.0;
    return 1.0 - std::min(std::abs(at.value - tab), 1.0);
}

double TabMotion::placeOf(const TabSpan &tab, double viewWidth, double first, double last,
                          bool mirrored)
{
    // The tab's middle in the row of tabs less half the view, as a scroll offset. That offset
    // counts from the startOffset before the first tab, which the source does not add (it adds
    // widget.padding only, :1896-1907, 2235-2237): the tab comes to rest by startOffset
    // beyond the middle of the view.
    const double offset = mirrored ? startOffset : -startOffset;
    const double place = tab.center() - viewWidth / 2.0 + offset;
    return std::max(first, std::min(place, last));
}

double TabMotion::placeAt(const QList<double> &places, const TabPosition &at)
{
    if (places.isEmpty())
        return 0.0;
    const double way = at.value - at.index;
    const int middle = tabAt(at.index, places.size());
    const int beside = tabAt(way < 0.0 ? at.index - 1 : at.index + 1, places.size());
    return lerp(places.at(middle), places.at(beside), std::min(std::abs(way), 1.0));
}

} // namespace Material3
