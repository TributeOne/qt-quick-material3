// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see dragfilter.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "dragfilter.h"

#include <QtCore/QHash>

#include <QtGui/QGuiApplication>
#include <QtGui/QPointerEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>

#include <cmath>

namespace Material3 {

// kTouchSlop (flutter: gestures/constants.dart:65)
static constexpr double touchSlop = 18.0;

bool PressTimer::advance(double milliseconds, double *excess)
{
    if (!isRunning())
        return false;
    elapsed += milliseconds;
    if (elapsed < duration)
        return false;
    *excess = elapsed - duration;
    stop();
    return true;
}

// The controls of the filters there are, in the program's thread
static QHash<const QQuickItem *, const DragFilter *> &controls()
{
    static QHash<const QQuickItem *, const DragFilter *> filters;
    return filters;
}

DragFilter::~DragFilter()
{
    forget();
}

void DragFilter::forget()
{
    QObject::disconnect(m_destroyed);
    if (m_listed)
        controls().remove(m_listed);
    m_listed = nullptr;
}

bool DragFilter::followsItsDrag(const QQuickItem *item, const QQuickItem *below,
                                const QPointF &scenePosition)
{
    for (; item && item != below; item = item->parentItem()) {
        if (const DragFilter *filter = controls().value(item))
            return filter->dragsFrom(scenePosition);
    }
    return false;
}

void DragFilter::setControl(QQuickItem *control)
{
    if (m_control == control)
        return;
    if (m_control) {
        keepGrab(false);
        m_control->removeEventFilter(this);
    }
    forget();
    m_state = Idle;
    m_control = control;
    if (m_control) {
        m_control->installEventFilter(this);
        m_listed = m_control;
        controls().insert(m_listed, this);
        m_destroyed = QObject::connect(m_control, &QObject::destroyed, this, [this] { forget(); });
    }
}

void DragFilter::abort()
{
    if (!isBusy())
        return;
    m_state = Over;
    keepGrab(false);
}

bool DragFilter::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_control)
        return false;
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
        return filterTouch(static_cast<QPointerEvent *>(event));
    default:
        // a canceled touch takes the press away from the control, which tells abort()
        return false;
    }
}

bool DragFilter::filterTouch(QPointerEvent *event)
{
    if (isBusy() && !m_touch) {
        event->ignore();
        return true;
    }
    if (m_state != Idle && m_touch) {
        if (const QEventPoint *point = event->pointById(m_pointId)) {
            if (point->state() == QEventPoint::Released) {
                event->accept();
                return release(*point);
            }
            if (point->state() == QEventPoint::Updated) {
                event->accept();
                return move(*point);
            }
        }
        // a second finger
        if (isBusy()) {
            event->accept();
            return true;
        }
    }
    for (const QEventPoint &point : event->points()) {
        if (point.state() != QEventPoint::Pressed)
            continue;
        press(event, point, true);
        break;
    }
    return false;
}

void DragFilter::press(const QPointerEvent *event, const QEventPoint &point, bool touch,
                       const QPointF &place)
{
    keepGrab(false);
    m_touch = touch;
    const QPointingDevice::PointerType pointer = event->pointerType();
    // computeHitSlop (flutter: gestures/events.dart:2552-2562)
    const bool precise = !m_touch && pointer != QPointingDevice::PointerType::Pen;
    m_dragSlop = precise ? m_preciseSlop : touchSlop;
    m_sideways = precise && m_preciseSideways;
    m_state = Pressed;
    m_pointId = point.id();
    m_start = place;
    m_draggable = pressBegan(m_start);
}

bool DragFilter::moveTo(const QPointF &place)
{
    if (m_state == Over)
        return true;
    const QPointF way = place - m_start;
    if (m_state == Dragging)
        return !dragMoved(place);
    if (m_draggable && std::abs(way.x()) > m_dragSlop
        && (!m_sideways || std::abs(way.x()) > std::abs(way.y()))) {
        m_state = Dragging;
        // before the template sees the move: it looks at the grab for its own drag
        keepGrab(true);
        return !dragBegan(place);
    }
    if (m_state == Pressed && std::hypot(way.x(), way.y()) > touchSlop) {
        m_state = Strayed;
        tapLost();
    }
    // At 45 degrees the source's sideways drag wins: both recognizers have their distance with
    // the same event, and that of the inner widget hears of it first
    if (m_keepsEarly)
        keepGrab(mayDragAlong(place)
                 && std::abs(way.x()) > QGuiApplication::styleHints()->startDragDistance());
    return true;
}

bool DragFilter::mayDragAlong(const QPointF &place) const
{
    const QPointF way = place - m_start;
    return m_draggable && std::abs(way.x()) >= std::abs(way.y());
}

bool DragFilter::releaseAt(const QPointF &place)
{
    const State ended = m_state;
    m_state = Idle;
    // a template may take its own position for the value with the grab kept
    keepGrab(false);
    switch (ended) {
    case Pressed:
        return !tapEnded(place);
    case Dragging:
        return !dragEnded(place);
    case Strayed:
        return !strayEnded();
    default:
        return true;
    }
}

void DragFilter::keepGrab(bool keep)
{
    if (m_kept == keep)
        return;
    m_kept = keep;
    if (!m_control)
        return;
    if (keep)
        grabKept();
    if (m_touch)
        m_control->setKeepTouchGrab(keep);
    else
        m_control->setKeepMouseGrab(keep);
}

} // namespace Material3
