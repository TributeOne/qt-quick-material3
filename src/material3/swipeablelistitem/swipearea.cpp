// SPDX-License-Identifier: BSD-3-Clause
// Derived from material-components-android 1.14.0, AndroidX customview 1.2.0, the Android
// framework and the Flutter framework, see swipearea.h.
// The copyright lines of the files it is derived from:
// Copyright 2025 The Android Open Source Project (mdc-android: listitem/ListItemLayout.java)
// Copyright 2018 The Android Open Source Project (androidx customview: ViewDragHelper.java)
// Copyright (C) 2006 The Android Open Source Project (android frameworks/base:
//     ViewConfiguration.java)
// Used under the Apache License 2.0, see THIRD_PARTY_NOTICES.md. Copyright 2014 The Flutter
// Authors. Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and
// all changes are part of this project (BSD-3-Clause, see LICENSE).

#include "swipearea.h"
#include "swipemotion.h"

#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtGui/QPointerEvent>

namespace Material3 {

static bool isTouchEvent(const QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
        return true;
    default:
        return false;
    }
}

static bool isMouseEvent(const QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
        return true;
    default:
        return false;
    }
}

SwipeInput::SwipeInput(SwipeArea *area) : m_area(area)
{
    // No grab before the drag: in a list the row keeps the touch only once it went 18 pixels
    // sideways, and a slanted move or one that turns up or down before that is the list's, as
    // on Android, where the list around the row checks its own slop first on each event (the
    // order of Android's views, not a rule of the library). Kept early, as Switch and Slider do,
    // a slanted move went to the row, and a touch that began sideways and turned vertical
    // stayed with it and moved neither.
    setKeepsEarly(false);
    // A mouse's press becomes a drag after the origin's touch slop of 8 (android frameworks/base
    // 1cdfff555f4a: core/java/android/view/ViewConfiguration.java:191), and only one that went
    // more sideways than up or down by then: a click that wobbles a pixel or two stays a click,
    // and a mouse's drag of a list that wobbles stays the list's. A finger's stays the style's 18
    // (DragFilter), the distance of the scrollers around the row.
    setPreciseDrag(8.0, true);
}

bool SwipeInput::eventFilter(QObject *, QEvent *)
{
    // DragFilter watches its control with an event filter. The area has its own events in its
    // handlers (filterOwn()) and those of the items inside it in childMouseEventFilter()
    // (filterChild()), so the filter lets every event pass.
    return false;
}

bool SwipeInput::filterChild(QPointerEvent *event)
{
    if (event->type() == QEvent::TouchCancel) {
        lose();
        return false;
    }
    if (isBusy()) {
        const QEventPoint *point =
                isTouch() ? event->pointById(pointId()) : &event->point(0);
        const auto *grabber = point ? qobject_cast<QQuickItem *>(event->exclusiveGrabber(*point))
                                    : nullptr;
        // what keeps its grab itself keeps it, as a Flickable leaves it to it
        if (grabber && grabber != m_area
            && (isTouch() ? grabber->keepTouchGrab() : grabber->keepMouseGrab())) {
            abort();
            return false;
        }
    }
    return handle(event);
}

void SwipeInput::filterOwn(QPointerEvent *event)
{
    if (event->type() == QEvent::TouchCancel) {
        lose();
        return;
    }
    handle(event);
}

bool SwipeInput::handle(QPointerEvent *event)
{
    const bool touch = isTouchEvent(event);
    if (!touch && !isMouseEvent(event))
        return false;
    const bool begins = touch ? event->type() == QEvent::TouchBegin
                              : event->type() == QEvent::MouseButtonPress;
    if (!touch && static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton
        && event->type() != QEvent::MouseMove) {
        // another button says nothing about this press
        return false;
    }
    if (begins) {
        // One pointer at a time: a second finger, or a mouse during a finger, is no new press
        // of the row. A press is followed until it ends, wherever it goes (watch()).
        if (isBusy())
            return false;
        for (const QEventPoint &point : event->points()) {
            if (point.state() != QEventPoint::Pressed)
                continue;
            const QPointF place = m_area->mapFromScene(point.scenePosition());
            press(event, point, touch, place);
            m_tracker.press(qint64(point.timestamp()), place.x());
            watch(event->pointingDevice());
            break;
        }
        return false;
    }
    if (!isBusy() || isTouch() != touch)
        return false;
    const QEventPoint *point = touch ? event->pointById(pointId()) : &event->point(0);
    if (!point)
        return false;
    const QPointF place = m_area->mapFromScene(point->scenePosition());
    m_event = event;
    if (point->state() == QEventPoint::Released) {
        // Android's VelocityTracker from the events' times and the places along the row, also
        // in a turned parent (SwipeVelocity), not Qt's estimate (QEventPoint::velocity()), which
        // jumps from event to event on a phone
        m_velocity = m_tracker.release(qint64(point->timestamp()));
        releaseAt(place);
    } else if (point->state() == QEventPoint::Updated) {
        m_tracker.move(qint64(point->timestamp()), place.x());
        moveTo(place);
    }
    m_event = nullptr;
    return event->exclusiveGrabber(*point) == m_area;
}

void SwipeInput::grabKept()
{
    // The drag, or a finger that goes sideways, is the row's: the area takes the grab from
    // the item inside it that has it, which tells canceled() (QQuickAbstractButton)
    if (!m_event)
        return;
    const QEventPoint *point = isTouch() ? m_event->pointById(pointId()) : &m_event->point(0);
    if (point && m_event->exclusiveGrabber(*point) != m_area)
        m_event->setExclusiveGrabber(*point, m_area);
}

// The press may go to another item than the row and its content without an event of the row:
// a Flickable takes it from the content, the system cancels it, it ends on an item that took it.
// The device says so (QPointingDevice::grabChanged()): the row lets the press go then, as it
// would have at its end.
void SwipeInput::watch(const QPointingDevice *device)
{
    QObject::disconnect(m_watch);
    if (!device)
        return;
    m_watch = QObject::connect(device, &QPointingDevice::grabChanged, this,
                               [this](QObject *grabber, QPointingDevice::GrabTransition transition,
                                      const QPointerEvent *, const QEventPoint &point) {
                                   if (!isBusy() || point.id() != pointId())
                                       return;
                                   if (transition == QPointingDevice::UngrabExclusive) {
                                       lose();
                                       return;
                                   }
                                   if (transition != QPointingDevice::GrabExclusive)
                                       return;
                                   const auto *item = qobject_cast<QQuickItem *>(grabber);
                                   if (grabber != m_area && !(item && m_area->isAncestorOf(item)))
                                       lose();
                               });
}

void SwipeInput::lose()
{
    if (!isBusy())
        return;
    const bool dragging = state() == Dragging;
    abort();
    if (dragging) {
        // This project's choice where the source is silent: a release without a velocity,
        // which decides by the place alone (swipearea.h)
        m_area->setDragging(false);
        emit m_area->dragEnded(0.0);
    }
}

bool SwipeInput::pressBegan(const QPointF &)
{
    return m_area->isInteractive();
}

bool SwipeInput::dragBegan(const QPointF &place)
{
    // the way up to here does not count (ViewDragHelper.java:1151-1173)
    m_lastX = place.x();
    m_area->setDragging(true);
    emit m_area->dragStarted();
    return false;
}

bool SwipeInput::dragMoved(const QPointF &place)
{
    const double delta = place.x() - m_lastX;
    m_lastX = place.x();
    if (delta != 0.0)
        emit m_area->dragMoved(delta);
    return false;
}

bool SwipeInput::dragEnded(const QPointF &place)
{
    dragMoved(place);
    m_area->setDragging(false);
    emit m_area->dragEnded(SwipeMotion::flingVelocity(m_velocity));
    return false;
}

SwipeArea::SwipeArea(QQuickItem *parent) : QQuickItem(parent), m_input(this)
{
    setAcceptTouchEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setFiltersChildMouseEvents(true);
    m_input.setControl(this);
}

SwipeArea::~SwipeArea()
{
    m_input.setControl(nullptr);
}

void SwipeArea::setInteractive(bool interactive)
{
    if (m_interactive == interactive)
        return;
    m_interactive = interactive;
    emit interactiveChanged();
}

void SwipeArea::setDragging(bool dragging)
{
    if (m_dragging == dragging)
        return;
    m_dragging = dragging;
    emit draggingChanged();
}

bool SwipeArea::childMouseEventFilter(QQuickItem *, QEvent *event)
{
    if (!isTouchEvent(event) && !isMouseEvent(event))
        return false;
    return m_input.filterChild(static_cast<QPointerEvent *>(event));
}

// A press that nothing in the row takes comes to the area, which may drag it
void SwipeArea::touchEvent(QTouchEvent *event)
{
    if (event->type() == QEvent::TouchBegin && !m_interactive) {
        event->ignore();
        return;
    }
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::mousePressEvent(QMouseEvent *event)
{
    if (!m_interactive || event->button() != Qt::LeftButton) {
        event->ignore();
        return;
    }
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::mouseMoveEvent(QMouseEvent *event)
{
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::mouseReleaseEvent(QMouseEvent *event)
{
    m_input.filterOwn(event);
    event->accept();
}

void SwipeArea::touchUngrabEvent()
{
    m_input.lose();
}

void SwipeArea::mouseUngrabEvent()
{
    m_input.lose();
}

} // namespace Material3
