// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): see fingerway.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "fingerway.h"

#include <QtQuick/QQuickItem>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

// kTouchSlop (gestures/constants.dart:65)
static constexpr double touchSlop = 18.0;

// _bigThresholdBreakDistance and motionStoppedDurationThreshold (widgets/scroll_activity.dart:319,
// 315)
static constexpr double deliberate = 24.0;
static constexpr qint64 stoppedAfter = 50;

void FingerWay::press(QPointF position, QSizeF scale, double standstill)
{
    *this = FingerWay();
    m_press = m_last = position;
    m_scale = scale;
    m_standstill = standstill;
    m_wholeX.begin(0);
    m_wholeY.begin(0);
}

void FingerWay::move(qint64 milliseconds, QPointF position)
{
    ++m_moves;
    const QPointF offset = position - std::exchange(m_last, position);
    m_wholeX.move(milliseconds, offset.x(), m_standstill);
    m_wholeY.move(milliseconds, offset.y(), m_standstill);
    if (m_any) {
        m_alongX.move(milliseconds, offset.x(), m_standstill);
        m_alongY.move(milliseconds, offset.y(), m_standstill);
    }
    const QPointF way = position - m_press;
    const double x = way.x() * m_scale.width();
    const double y = way.y() * m_scale.height();
    if (!m_x && std::abs(x) > touchSlop)
        m_x = m_moves;
    if (!m_y && std::abs(y) > touchSlop)
        m_y = m_moves;
    if (!m_any && std::hypot(x, y) > touchSlop) {
        m_any = m_moves;
        m_alongX.begin(milliseconds);
        m_alongY.begin(milliseconds);
    }
}

void FingerWay::Drag::begin(qint64 milliseconds)
{
    sinceStop = 0.0;
    moved = milliseconds;
}

// _adjustForScrollStartThreshold() (widgets/scroll_activity.dart:350-394)
void FingerWay::Drag::move(qint64 milliseconds, double offset, double standstill)
{
    if (standstill <= 0.0) {
        sum += offset;
        return;
    }
    if (offset == 0.0) {
        if (!sinceStop && milliseconds - moved > stoppedAfter)
            sinceStop = 0.0;
        return;
    }
    moved = milliseconds;
    if (sinceStop) {
        *sinceStop += offset;
        if (!(std::abs(*sinceStop) > standstill))
            return;
        sinceStop.reset();
        if (!(std::abs(offset) > deliberate))
            offset = std::copysign(std::min(standstill / 3.0, std::abs(offset)), offset);
    }
    sum += offset;
}

bool scrolls(const QQuickItem *item, Qt::Orientation axis)
{
    // by name: Flickable's class is private
    if (!item->inherits("QQuickFlickable") || !item->isEnabled()
        || !item->property("interactive").toBool())
        return false;
    const bool vertical = axis == Qt::Vertical;
    const int direction = item->property("flickableDirection").toInt();
    constexpr int horizontalFlick = 1;
    constexpr int verticalFlick = 2;
    if (direction == (vertical ? horizontalFlick : verticalFlick))
        return false;
    // ListView and GridView
    if (vertical && item->inherits("QQuickItemView"))
        return true;
    const auto of = [item](const char *name) { return item->property(name).toDouble(); };
    return vertical ? of("contentHeight") + of("topMargin") + of("bottomMargin") > item->height()
                    : of("contentWidth") + of("leftMargin") + of("rightMargin") > item->width();
}

// Whether what goes along that axis of the item goes the view's way
static bool goesAlong(const QQuickItem *item, Qt::Orientation axis, const QQuickItem *view,
                      Qt::Orientation orientation)
{
    const QPointF end = axis == Qt::Vertical ? QPointF(0.0, 1.0) : QPointF(1.0, 0.0);
    const QPointF way = view->mapFromItem(item, end) - view->mapFromItem(item, QPointF());
    const bool vertical = std::abs(way.y()) > std::abs(way.x());
    return vertical == (orientation == Qt::Vertical);
}

FingerRivals rivalsOf(const QQuickItem *view, Qt::Orientation orientation,
                      const QQuickItem *pressed)
{
    FingerRivals rivals;
    if (!view)
        return rivals;
    bool inside = pressed && pressed != view;
    for (const QQuickItem *item = inside ? pressed : view; item; item = item->parentItem()) {
        if (item == view) {
            inside = false;
            continue;
        }
        for (const Qt::Orientation axis : { Qt::Horizontal, Qt::Vertical }) {
            if (!scrolls(item, axis))
                continue;
            const bool along = goesAlong(item, axis, view, orientation);
            if (inside)
                (along ? rivals.insideAlong : rivals.insideAcross) = true;
            else
                (along ? rivals.aroundAlong : rivals.aroundAcross) = true;
        }
    }
    return rivals;
}

bool isDragOf(Qt::Orientation orientation, const FingerRivals &rivals, const FingerWay &way)
{
    // too short to be anybody's, or two fingers on a touchpad
    if (!way.began())
        return true;
    if (rivals.insideAlong)
        return false;
    if (!rivals.insideAcross && !rivals.aroundAcross)
        return true;
    // beside another one it is no longer enough that the finger is no tap
    const int along = way.beganAlong(orientation);
    const int other = way.beganAlong(orientation == Qt::Vertical ? Qt::Horizontal : Qt::Vertical);
    if (!along)
        return false;
    return !other || (rivals.insideAcross ? along < other : along <= other);
}

} // namespace Material3
