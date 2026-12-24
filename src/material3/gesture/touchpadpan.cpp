// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see touchpadpan.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "touchpadpan.h"

#include <QtCore/QCoreApplication>

namespace Material3 {

TouchpadPan::TouchpadPan(QQuickItem *parent) : QQuickItem(parent) { }

void TouchpadPan::setBlocked(bool blocked)
{
    if (m_blocked == blocked)
        return;
    m_blocked = blocked;
    emit blockedChanged();
}

void TouchpadPan::setState(State state)
{
    m_state = state;
    QQuickWindow *wanted = state == State::None ? nullptr : window();
    if (m_filtered == wanted)
        return;
    if (m_filtered)
        m_filtered->removeEventFilter(this);
    m_filtered = wanted;
    if (wanted)
        wanted->installEventFilter(this);
}

// What Qt Quick sends to the item under the cursor: of interest is only the begin of a pan
// while none is this item's. Everything else comes through the filter.
void TouchpadPan::wheelEvent(QWheelEvent *event)
{
    if (m_state != State::None || event->phase() != Qt::ScrollBegin) {
        event->ignore();
        return;
    }
    m_pan = 0.0;
    m_last.reset();
    m_tracker.press(qint64(event->timestamp()), 0.0);
    setState(State::Possible);
    emit pressed(event->position().x(), event->position().y());
    if (m_state != State::Possible) {
        // what heard of the press ended the pan (cancel())
        event->ignore();
        return;
    }
    if (m_blocked) {
        setState(State::None);
        emit released();
        event->ignore();
        return;
    }
    event->accept();
}

bool TouchpadPan::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::Wheel || m_state == State::None || watched != m_filtered)
        return false;
    if (!take(static_cast<QWheelEvent *>(event)))
        return false;
    event->accept();
    return true;
}

// A wheel event of the window while a pan is this item's; whether it belongs to the pan
bool TouchpadPan::take(QWheelEvent *event)
{
    const qint64 time = qint64(event->timestamp());
    const Qt::ScrollPhase phase = event->phase();
    switch (m_state) {
    case State::None:
        return false;
    case State::Possible:
    case State::Accepted:
        switch (phase) {
        case Qt::NoScrollPhase:
            // a mouse wheel meanwhile
            return false;
        case Qt::ScrollBegin:
            return true;
        case Qt::ScrollUpdate:
            update(time, event->pixelDelta().y());
            return true;
        case Qt::ScrollEnd:
            lift(time, false);
            return true;
        case Qt::ScrollMomentum:
            lift(time, true);
            return true;
        }
        return false;
    case State::Coasting:
        if (phase == Qt::ScrollMomentum)
            return true;
        setState(State::None);
        return phase == Qt::ScrollEnd;
    case State::Ended:
        if (phase == Qt::ScrollBegin && !event->pixelDelta().isNull()) {
            m_begin.reset(event->clone());
            m_state = State::Tentative;
            return true;
        }
        setState(State::None);
        return false;
    case State::Tentative: {
        const std::unique_ptr<QWheelEvent> begin = std::move(m_begin);
        if (phase == Qt::ScrollMomentum) {
            m_state = State::Coasting;
            return true;
        }
        if (phase == Qt::ScrollEnd) {
            // a momentum that is over with its begin
            setState(State::None);
            return true;
        }
        // Fingers: the begin goes the way of every begin, to what lies under the cursor,
        // which may be this item. The filter stays meanwhile and lets it pass (None).
        m_state = State::None;
        QCoreApplication::sendEvent(m_filtered, begin.get());
        if (m_state == State::None) {
            setState(State::None);
            return false;
        }
        return take(event);
    }
    }
    return false;
}

void TouchpadPan::update(qint64 time, qreal delta)
{
    if (m_last)
        m_tracker.move(m_last->time, m_pan);
    m_last = Update { time, delta };
    m_pan += delta;
    if (m_state == State::Accepted) {
        if (delta != 0.0)
            emit moved(delta);
    } else if (qAbs(m_pan) > slop) {
        m_state = State::Accepted;
        emit started();
    }
}

// The fingers lift: at the end of the scroll, or at the first event of a momentum, before
// which the last update was the momentum's begin and none of the fingers
void TouchpadPan::lift(qint64 time, bool momentum)
{
    const bool accepted = m_state == State::Accepted;
    bool dragged = accepted;
    if (m_last && momentum) {
        dragged = accepted && qAbs(m_pan - m_last->delta) > slop;
        time = m_last->time;
    } else if (m_last) {
        m_tracker.move(m_last->time, m_pan);
    }
    m_last.reset();
    const qreal velocity = dragged ? m_tracker.release(time) : 0.0;
    m_state = momentum ? State::Coasting : State::Ended;
    if (accepted)
        emit ended(velocity);
    else
        emit released();
}

// The pan ends where it is, as a drag that is canceled (flutter: widgets/scrollable.dart:
// 895-909, widgets/scroll_activity.dart:444-447)
void TouchpadPan::cancel()
{
    const State state = m_state;
    setState(State::None);
    m_last.reset();
    m_begin.reset();
    if (state == State::Accepted)
        emit ended(0.0);
    else if (state == State::Possible)
        emit released();
}

void TouchpadPan::itemChange(ItemChange change, const ItemChangeData &value)
{
    if (change == ItemSceneChange
        || ((change == ItemVisibleHasChanged || change == ItemEnabledHasChanged)
            && !value.boolValue)) {
        cancel();
    }
    QQuickItem::itemChange(change, value);
}

} // namespace Material3
