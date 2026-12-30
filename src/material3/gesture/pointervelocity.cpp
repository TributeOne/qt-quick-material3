// SPDX-License-Identifier: BSD-3-Clause
// Derived from Android's VelocityTracker, AndroidX customview 1.2.0 and the Android framework,
// see pointervelocity.h.
// Copyright (C) 2012 The Android Open Source Project. Copyright 2018 The Android Open Source
// Project. Copyright (C) 2006 The Android Open Source Project.
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references as in pointervelocity.h.

#include "pointervelocity.h"

#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtGui/QEventPoint>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointerEvent>
#include <QtGui/QWheelEvent>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Material3 {

void PointerVelocity::press(qint64 milliseconds, double position)
{
    // ACTION_DOWN: clear() before the movement (VT:284-288)
    m_movements.clear();
    m_last.reset();
    add(milliseconds, position);
}

void PointerVelocity::move(qint64 milliseconds, double position)
{
    add(milliseconds, position);
}

void PointerVelocity::add(qint64 milliseconds, double position)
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

double PointerVelocity::release(qint64 milliseconds) const
{
    // ACTION_UP (VT:309-330): no movement; stopped beyond 40 ms, no velocity
    if (!m_last || milliseconds - *m_last > stoppedTime)
        return 0.0;
    return velocity().value_or(0.0);
}

std::optional<double> PointerVelocity::velocity() const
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

// clampMag (VDH:1556-1564)
double PointerVelocity::fling(double velocity)
{
    const double magnitude = std::abs(velocity);
    if (magnitude < minFlingVelocity)
        return 0.0;
    if (magnitude > maxFlingVelocity)
        return velocity > 0.0 ? maxFlingVelocity : -maxFlingVelocity;
    return velocity;
}

ReleaseVelocity::ReleaseVelocity(QObject *parent) : QObject(parent) { }

ReleaseVelocity::~ReleaseVelocity()
{
    if (m_window)
        m_window->removeEventFilter(this);
}

void ReleaseVelocity::setItem(QQuickItem *item)
{
    if (m_item == item)
        return;
    const QPointer<ReleaseVelocity> self(this);
    disconnect(m_windowChanged);
    if (m_item) {
        disconnect(m_item, &QQuickItem::visibleChanged, this, &ReleaseVelocity::tellHidden);
        disconnect(m_item, &QObject::destroyed, this, &ReleaseVelocity::tellLifted);
    }
    m_item = item;
    if (item) {
        m_windowChanged = connect(item, &QQuickItem::windowChanged, this,
                                  &ReleaseVelocity::watchWindow);
        connect(item, &QQuickItem::visibleChanged, this, &ReleaseVelocity::tellHidden);
        connect(item, &QObject::destroyed, this, &ReleaseVelocity::tellLifted);
    }
    watchWindow();
    // a slot of velocityChanged() or pannedChanged() may have deleted this
    if (!self)
        return;
    emit itemChanged();
    if (self)
        tellLifted();
}

void ReleaseVelocity::setTracker(Tracker tracker)
{
    if (m_tracker == tracker)
        return;
    m_tracker = tracker;
    // the press that is followed was fed to the other one
    m_device = nullptr;
    m_dragging = false;
    m_fingers.clear();
    const QPointer<ReleaseVelocity> self(this);
    setVelocity(0.0, 0.0);
    emit trackerChanged();
    if (self)
        tellLifted();
}

void ReleaseVelocity::setScrollPlatform(ScrollFling::Platform platform)
{
    if (m_scrollPlatform == platform)
        return;
    m_scrollPlatform = platform;
    m_fingers.clear();
    const QPointer<ReleaseVelocity> self(this);
    setVelocity(0.0, 0.0);
    if (self)
        tellLifted();
}

// sendDragStart() and the sendDragEvent() after it (compose foundation 1.12.0:
// gestures/Draggable.kt:970-971): the press, then the event with which the drag began
void ReleaseVelocity::startDrag()
{
    if (m_tracker != Compose || !m_device || m_dragging)
        return;
    m_dragging = true;
    m_composeX.press(m_down.time, m_down.position.x());
    m_composeY.press(m_down.time, m_down.position.y());
    if (m_moved) {
        m_composeX.move(m_latest.time, m_latest.position.x());
        m_composeY.move(m_latest.time, m_latest.position.y());
    }
}

// considerFling of a drag along one axis (flutter 3.47.9: gestures/monodrag.dart:942-962)
double ReleaseVelocity::flutterFling(const ComposeVelocity &tracker, qint64 time) const
{
    // kMinFlingVelocity, kMaxFlingVelocity (gestures/constants.dart:90, 95), and
    // computeHitSlop: kPrecisePointerHitSlop for a mouse, kTouchSlop otherwise
    // (gestures/events.dart:2552-2563, constants.dart:103, 65)
    static constexpr double minVelocity = 50.0;
    static constexpr double maxVelocity = 8000.0;
    const double minDistance = m_mouse ? 1.0 : 18.0;
    const double velocity = tracker.release(time);
    if (!(std::abs(velocity) > minVelocity)
        || !(std::abs(tracker.releaseOffset(time)) > minDistance)) {
        return 0.0;
    }
    return std::clamp(velocity, -maxVelocity, maxVelocity);
}

void ReleaseVelocity::reset()
{
    setVelocity(0.0, 0.0);
}

void ReleaseVelocity::watchWindow()
{
    QQuickWindow *window = m_item ? m_item->window() : nullptr;
    if (m_window == window)
        return;
    if (m_window)
        m_window->removeEventFilter(this);
    m_window = window;
    m_device = nullptr;
    m_fingers.clear();
    setVelocity(0.0, 0.0);
    if (window)
        window->installEventFilter(this);
    // ~QQuickItem() takes the item out of its window, and nothing may be asked of it then: its
    // destroyed() comes first. One that lives is hidden by it, and that tells at once, but for one
    // that goes straight into another window.
    if (m_toldDown) {
        QMetaObject::invokeMethod(this, [this] {
            if (m_fingers.isEmpty())
                tellLifted();
        }, Qt::QueuedConnection);
    }
    if (std::exchange(m_panned, false))
        emit pannedChanged();
}

// A release of a point that is not followed has no velocity: the place decides
void ReleaseVelocity::releaseUnfollowed(const QPointerEvent *event)
{
    for (const QEventPoint &point : event->points()) {
        if (point.state() == QEventPoint::Released) {
            setVelocity(0.0, 0.0);
            return;
        }
    }
}

void ReleaseVelocity::setVelocity(qreal x, qreal y)
{
    if (m_x == x && m_y == y)
        return;
    m_x = x;
    m_y = y;
    emit velocityChanged();
}

// ------------------------------------------------------------------------- a scroll view's

// dragStartDistanceMotionThreshold of the scroll views of iOS and macOS (flutter 3.47.9:
// widgets/scroll_physics.dart:804)
static constexpr double standstill = 3.5;

ReleaseVelocity::Finger *ReleaseVelocity::finger(const QPointingDevice *device, int id)
{
    const auto found = std::find_if(m_fingers.begin(), m_fingers.end(), [&](const Finger &finger) {
        return finger.device == device && finger.id == id;
    });
    return found == m_fingers.end() ? nullptr : &*found;
}

void ReleaseVelocity::pressFinger(const QPointingDevice *device, int id, qint64 time,
                                  QPointF scenePos)
{
    if (Finger *before = finger(device, id))
        m_fingers.removeAt(before - m_fingers.data());
    if (!m_item->isVisible() || !m_item->isEnabled())
        return;
    bool invertible = false;
    const QTransform toItem = m_item->itemTransform(nullptr, nullptr).inverted(&invertible);
    const QPointF position = toItem.map(scenePos);
    if (!invertible || !m_item->contains(position))
        return;
    m_cameDown = true;
    m_fingers.append({ device, id, toItem, ScrollFling(m_scrollPlatform),
                       ScrollFling(m_scrollPlatform), FingerWay(), QElapsedTimer() });
    m_alone = std::count_if(m_fingers.cbegin(), m_fingers.cend(), [device](const Finger &finger) {
                  return finger.device == device;
              }) == 1;
    m_liftedWay = FingerWay();
    // a touchpad's way begins at 0
    const QPointF from = id == touchpad ? QPointF() : position;
    Finger &pressed = m_fingers.last();
    pressed.x.press(time, from.x());
    pressed.y.press(time, from.y());
    const QTransform toScene = toItem.inverted();
    pressed.way.press(from,
                      QSizeF(std::hypot(toScene.m11(), toScene.m12()),
                             std::hypot(toScene.m21(), toScene.m22())),
                      m_scrollPlatform == ScrollFling::Android ? 0.0 : standstill);
    pressed.sinceMove.start();
}

void ReleaseVelocity::moveFinger(Finger *finger, qint64 time, QPointF position)
{
    finger->x.move(time, position.x());
    finger->y.move(time, position.y());
    finger->way.move(time, position);
    finger->sinceMove.start();
}

void ReleaseVelocity::lift(Finger *finger)
{
    const qint64 rested = finger->sinceMove.elapsed();
    const QPointF velocity(finger->x.release(rested), finger->y.release(rested));
    const bool touches = finger->device->type() == QInputDevice::DeviceType::TouchScreen;
    m_liftedWay = touches ? finger->way : FingerWay();
    m_fingers.removeAt(finger - m_fingers.data());
    setVelocity(velocity.x(), velocity.y());
}

void ReleaseVelocity::tellLifted()
{
    if (std::exchange(m_toldDown, false))
        emit lifted();
}

// Its fingers go on being followed, for the velocity. Those on a touchpad are no grab that is lost
// with it: a Flickable that is shown again scrolls on.
void ReleaseVelocity::tellHidden()
{
    if (m_item && !m_item->isVisible() && !(m_fingers.size() == 1 && m_fingers[0].id == touchpad))
        tellLifted();
}

void ReleaseVelocity::followFingers(const QPointerEvent *event)
{
    const QPointingDevice *device = event->pointingDevice();
    // The release of a mouse may never come to this window (a popup window takes it)
    if (event->type() == QEvent::MouseMove
        && static_cast<const QMouseEvent *>(event)->buttons() == Qt::NoButton) {
        m_fingers.removeIf([device](const Finger &finger) {
            return finger.device == device && finger.id != touchpad;
        });
        return;
    }
    if (event->type() == QEvent::TouchCancel || event->type() == QEvent::TouchBegin) {
        const auto first = std::find_if(m_fingers.begin(), m_fingers.end(),
                                        [device](const Finger &finger) {
                                            return finger.device == device && finger.id != touchpad;
                                        });
        if (event->type() == QEvent::TouchCancel && first != m_fingers.end())
            lift(&*first);
        else
            setVelocity(0.0, 0.0);
        m_fingers.removeIf([device](const Finger &finger) {
            return finger.device == device && finger.id != touchpad;
        });
        if (event->type() == QEvent::TouchCancel)
            return;
    }
    bool lifted = false;
    for (const QEventPoint &point : event->points()) {
        const qint64 time = qint64(point.timestamp());
        Finger *followed = point.state() == QEventPoint::Pressed ? nullptr
                                                                 : finger(device, point.id());
        // position(), not scenePosition(): see eventFilter()
        switch (point.state()) {
        case QEventPoint::Pressed:
            setVelocity(0.0, 0.0);
            pressFinger(device, point.id(), time, point.position());
            break;
        case QEventPoint::Updated:
            if (followed)
                moveFinger(followed, time, followed->toItem.map(point.position()));
            break;
        case QEventPoint::Released:
            // the first of several
            if (followed && !lifted) {
                // The source hears of a move to where a finger lifts, which the trackers do not
                // (flutter: engine/src/flutter/lib/ui/window/pointer_data_packet_converter.cc,
                // kUp; gestures/monodrag.dart:656-660)
                followed->way.move(time, followed->toItem.map(point.position()));
                lift(followed);
                lifted = true;
            } else if (followed) {
                m_fingers.removeAt(followed - m_fingers.data());
            } else if (!lifted) {
                setVelocity(0.0, 0.0);
            }
            break;
        default:
            break;
        }
    }
}

void ReleaseVelocity::followTouchpad(const QWheelEvent *event)
{
    const QPointingDevice *device = event->pointingDevice();
    const qint64 time = qint64(event->timestamp());
    Finger *pan = finger(device, touchpad);
    switch (event->phase()) {
    case Qt::ScrollBegin: {
        const QPointer<ReleaseVelocity> self(this);
        setVelocity(0.0, 0.0);
        // a slot of velocityChanged() may have deleted this, or taken the item away
        if (!self || !m_item)
            return;
        m_pan = QPointF();
        pressFinger(device, touchpad, time, event->position());
        break;
    }
    case Qt::ScrollUpdate:
        if (pan) {
            m_pan += event->pixelDelta();
            moveFinger(pan, time, m_pan);
        }
        break;
    case Qt::ScrollMomentum:
    case Qt::ScrollEnd:
        if (!pan) {
            setVelocity(0.0, 0.0);
            break;
        }
        if (event->phase() == Qt::ScrollMomentum) {
            pan->x.withdraw();
            pan->y.withdraw();
        }
        lift(pan);
        break;
    case Qt::NoScrollPhase:
        break;
    }
}

bool ReleaseVelocity::eventFilter(QObject *watched, QEvent *event)
{
    // Nothing more comes to a window that is hidden
    if (event->type() == QEvent::Hide) {
        tellLifted();
        return false;
    }
    if (!event->isPointerEvent() || !m_item)
        return QObject::eventFilter(watched, event);
    if (m_tracker == ScrollView) {
        const QPointer<ReleaseVelocity> self(this);
        // a window that has gone may not have the event (QObject::installEventFilter())
        const QPointer<QObject> window(watched);
        m_cameDown = false;
        const bool wasPanned = m_panned;
        m_panned = event->type() == QEvent::Wheel
                && static_cast<const QWheelEvent *>(event)->phase() != Qt::NoScrollPhase;
        const bool changed = m_panned != wasPanned;
        switch (event->type()) {
        case QEvent::Wheel:
            followTouchpad(static_cast<const QWheelEvent *>(event));
            break;
        case QEvent::MouseMove:
            if (m_fingers.isEmpty())
                break;
            Q_FALLTHROUGH();
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        case QEvent::TouchEnd:
        case QEvent::TouchCancel:
        case QEvent::TabletPress:
        case QEvent::TabletMove:
        case QEvent::TabletRelease:
            followFingers(static_cast<const QPointerEvent *>(event));
            break;
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
            if (static_cast<const QMouseEvent *>(event)->button() == Qt::LeftButton)
                followFingers(static_cast<const QPointerEvent *>(event));
            break;
        default:
            break;
        }
        // a slot of velocityChanged() may have deleted this, and one of these two may too
        if (!self)
            return !window;
        if (m_cameDown) {
            m_toldDown = true;
            emit pressed();
        } else if (m_fingers.isEmpty()) {
            tellLifted();
        }
        if (self && changed)
            emit pannedChanged();
        return !window;
    }
    auto *pointerEvent = static_cast<QPointerEvent *>(event);
    const bool mouse = event->type() == QEvent::MouseButtonPress
            || event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonRelease;
    const bool begins = event->type() == QEvent::MouseButtonPress
            || event->type() == QEvent::TouchBegin || event->type() == QEvent::TabletPress;
    if (mouse && event->type() != QEvent::MouseMove
        && static_cast<const QMouseEvent *>(event)->button() != Qt::LeftButton) {
        // another button says nothing about this press
        return QObject::eventFilter(watched, event);
    }
    if (event->type() == QEvent::TouchCancel) {
        if (m_device == pointerEvent->pointingDevice())
            m_device = nullptr;
        setVelocity(0.0, 0.0);
        return QObject::eventFilter(watched, event);
    }
    // A press that begins a sequence, of any device, on the item or elsewhere, ends the press
    // that is followed, whose release may never come to this window (a popup window takes a
    // mouse release), and the velocity of the last release
    if (begins) {
        m_device = nullptr;
        setVelocity(0.0, 0.0);
    }
    if (!m_device) {
        // a press on the item begins anew: the first of a sequence, or a finger pressed while
        // no press is followed; a point pressed elsewhere that comes to the item is not
        // followed
        for (const QEventPoint &point : pointerEvent->points()) {
            if (point.state() != QEventPoint::Pressed)
                continue;
            // its place in the window: scenePosition() is still that on the screen before the
            // window has handled the event (Qt 6.11.3: qguiapplication.cpp, processTouchEvent())
            if (!m_item->contains(m_item->mapFromScene(point.position())))
                continue;
            m_device = pointerEvent->pointingDevice();
            m_pointId = point.id();
            m_mouse = mouse;
            const qint64 time = qint64(point.timestamp());
            if (m_tracker == Compose) {
                // held until the drag begins (startDrag())
                m_down = { time, point.position() };
                m_moved = false;
                m_dragging = false;
            } else if (m_tracker == Flutter) {
                m_composeX.press(time, point.position().x());
                m_composeY.press(time, point.position().y());
            } else {
                m_trackerX.press(time, point.position().x());
                m_trackerY.press(time, point.position().y());
            }
            setVelocity(0.0, 0.0);
            break;
        }
        if (!m_device)
            releaseUnfollowed(pointerEvent);
        return QObject::eventFilter(watched, event);
    }
    if (pointerEvent->pointingDevice() != m_device || mouse != m_mouse) {
        releaseUnfollowed(pointerEvent);
        return QObject::eventFilter(watched, event);
    }
    const QEventPoint *point = mouse ? &pointerEvent->point(0)
                                     : pointerEvent->pointById(m_pointId);
    if (!point) {
        releaseUnfollowed(pointerEvent);
        return QObject::eventFilter(watched, event);
    }
    const qint64 time = qint64(point->timestamp());
    if (point->state() == QEventPoint::Released) {
        m_device = nullptr;
        if (m_tracker == Flutter)
            setVelocity(flutterFling(m_composeX, time), flutterFling(m_composeY, time));
        else if (m_tracker != Compose)
            setVelocity(m_trackerX.release(time), m_trackerY.release(time));
        else if (m_dragging)
            setVelocity(m_composeX.release(time), m_composeY.release(time));
        else
            setVelocity(0.0, 0.0);
        m_dragging = false;
    } else if (point->state() == QEventPoint::Updated) {
        if (m_tracker == Flutter) {
            m_composeX.move(time, point->position().x());
            m_composeY.move(time, point->position().y());
        } else if (m_tracker != Compose) {
            m_trackerX.move(time, point->position().x());
            m_trackerY.move(time, point->position().y());
        } else if (m_dragging) {
            m_composeX.move(time, point->position().x());
            m_composeY.move(time, point->position().y());
        } else {
            // before the drag: only the last one is kept, which begins it if it does
            m_latest = { time, point->position() };
            m_moved = true;
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace Material3
