// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and the Flutter framework, see switchinput.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "switchinput.h"
#include "switchmotion.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QStyleHints>

#include <cmath>

namespace Material3 {

// kTouchSlop and kPrecisePointerHitSlop (flutter: gestures/constants.dart:65, 103)
static constexpr double touchSlop = 18.0;
static constexpr double preciseSlop = 1.0;

SwitchInput::SwitchInput(SwitchMotion *motion) : m_motion(motion) { }

void SwitchInput::setControl(QQuickItem *control)
{
    if (m_control == control)
        return;
    if (m_control) {
        keepGrab(false);
        m_control->removeEventFilter(this);
    }
    m_state = Idle;
    m_control = control;
    if (m_control)
        m_control->installEventFilter(this);
}

void SwitchInput::abort()
{
    if (!isBusy())
        return;
    m_state = Over;
    keepGrab(false);
}

bool SwitchInput::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != m_control)
        return false;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
        return filterMouse(static_cast<QPointerEvent *>(event));
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
        return filterTouch(static_cast<QPointerEvent *>(event));
    default:
        // a canceled touch takes the press away from the control (SwitchMotion::setPressed)
        return false;
    }
}

bool SwitchInput::filterMouse(QPointerEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        if (static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton)
            return false;
        if (isBusy() && m_touch) {
            // one pointer at a time
            event->ignore();
            return true;
        }
        press(event, event->point(0), false);
        return false;
    }
    if (m_state == Idle || m_touch)
        return false;
    event->accept();
    if (event->type() == QEvent::MouseMove)
        return move(event->point(0));
    // another button let go says nothing about this press
    return static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton || release();
}

bool SwitchInput::filterTouch(QPointerEvent *event)
{
    if (isBusy() && !m_touch) {
        event->ignore();
        return true;
    }
    if (m_state != Idle && m_touch) {
        if (const QEventPoint *point = event->pointById(m_pointId)) {
            if (point->state() == QEventPoint::Released) {
                event->accept();
                return release();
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

void SwitchInput::press(const QPointerEvent *event, const QEventPoint &point, bool touch)
{
    keepGrab(false);
    m_touch = touch;
    const QPointingDevice::PointerType pointer = event->pointerType();
    // computeHitSlop (flutter: gestures/events.dart:2552-2562)
    m_dragSlop = !m_touch && pointer != QPointingDevice::PointerType::Pen ? preciseSlop
                                                                         : touchSlop;
    m_state = Pressed;
    m_pointId = point.id();
    m_start = point.position();
    m_onSwitch = m_area && m_area->contains(m_area->mapFromItem(m_control, m_start));
    m_motion->beginPress(m_onSwitch);
}

// Whether the move is kept from the control
bool SwitchInput::move(const QEventPoint &point)
{
    if (m_state == Over)
        return true;
    const QPointF way = point.position() - m_start;
    if (m_state == Dragging) {
        // primaryDelta (switch.dart:851-856)
        const double step = point.position().x() - m_lastX;
        m_lastX = point.position().x();
        m_motion->moveDrag(m_mirrored ? -step : step);
        return false;
    }
    if (m_onSwitch && std::abs(way.x()) > m_dragSlop) {
        m_state = Dragging;
        // DragStartBehavior.start (switch.dart:677): the way up to here does not count
        m_lastX = point.position().x();
        // before the template sees the move: with the grab kept it begins no drag itself
        keepGrab(true);
        m_motion->beginDrag();
        return false;
    }
    if (m_state == Pressed && std::hypot(way.x(), way.y()) > touchSlop) {
        m_state = Strayed;
        m_motion->loseTap();
    }
    keepGrab(m_onSwitch && std::abs(way.x()) > std::abs(way.y())
             && std::abs(way.x()) > QGuiApplication::styleHints()->startDragDistance());
    return true;
}

// Whether the release is kept from the control
bool SwitchInput::release()
{
    const State ended = m_state;
    m_state = Idle;
    // the template would take its own position for the value with the grab kept
    keepGrab(false);
    switch (ended) {
    case Pressed:
        m_motion->endPress();
        return false;
    case Dragging:
        return !m_motion->endDrag();
    default:
        return true;
    }
}

void SwitchInput::keepGrab(bool keep)
{
    if (m_kept == keep)
        return;
    m_kept = keep;
    if (!m_control)
        return;
    if (m_touch)
        m_control->setKeepTouchGrab(keep);
    else
        m_control->setKeepMouseGrab(keep);
}

} // namespace Material3
