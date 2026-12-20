// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and the Flutter framework, see switchinput.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "switchinput.h"
#include "switchmotion.h"

#include <QtGui/QMouseEvent>

namespace Material3 {

SwitchInput::SwitchInput(SwitchMotion *motion) : m_motion(motion) { }

bool SwitchInput::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != control())
        return false;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
        return filterMouse(static_cast<QPointerEvent *>(event));
    default:
        return DragFilter::eventFilter(watched, event);
    }
}

bool SwitchInput::filterMouse(QPointerEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        if (static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton)
            return false;
        if (isBusy() && isTouch()) {
            // one pointer at a time
            event->ignore();
            return true;
        }
        press(event, event->point(0), false);
        return false;
    }
    if (state() == Idle || isTouch())
        return false;
    event->accept();
    if (event->type() == QEvent::MouseMove)
        return move(event->point(0));
    // another button let go says nothing about this press
    return static_cast<QMouseEvent *>(event)->button() != Qt::LeftButton
            || release(event->point(0));
}

bool SwitchInput::pressBegan(const QPointF &place)
{
    const bool onSwitch = m_area && m_area->contains(m_area->mapFromItem(control(), place));
    m_motion->beginPress(onSwitch);
    return onSwitch;
}

bool SwitchInput::dragsFrom(const QPointF &scenePosition) const
{
    return m_area && m_area->contains(m_area->mapFromScene(scenePosition));
}

void SwitchInput::tapLost()
{
    m_motion->loseTap();
}

bool SwitchInput::dragBegan(const QPointF &place)
{
    // DragStartBehavior.start (switch.dart:677): the way up to here does not count
    m_lastX = place.x();
    m_motion->beginDrag();
    return true;
}

bool SwitchInput::dragMoved(const QPointF &place)
{
    // primaryDelta (switch.dart:851-856)
    const double step = place.x() - m_lastX;
    m_lastX = place.x();
    m_motion->moveDrag(m_mirrored ? -step : step);
    return true;
}

bool SwitchInput::tapEnded(const QPointF &)
{
    m_motion->endPress();
    return true;
}

bool SwitchInput::dragEnded(const QPointF &)
{
    return m_motion->endDrag();
}

} // namespace Material3
