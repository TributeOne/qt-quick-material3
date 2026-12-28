// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see rangesliderinput.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "rangesliderinput.h"
#include "rangeslidermotion.h"

#include <QtGui/QPointerEvent>
#include <QtGui/QPointingDevice>
#include <QtCore/QPointer>

namespace Material3 {

RangeSliderInput::RangeSliderInput(RangeSliderMotion *motion)
    : SliderInput(motion), m_range(motion)
{
}

RangeSliderInput::~RangeSliderInput()
{
    QObject::disconnect(m_watch);
}

void RangeSliderInput::abort()
{
    if (m_mouseKept && control())
        control()->setKeepMouseGrab(false);
    m_mouseKept = false;
    SliderInput::abort();
}

bool RangeSliderInput::eventFilter(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    const bool touch = type == QEvent::TouchBegin || type == QEvent::TouchUpdate
            || type == QEvent::TouchEnd;
    const bool followed = isFollowing();
    if (watched == control() && touch && (!followed || isBusy())) {
        auto *pointer = static_cast<QPointerEvent *>(event);
        const QEventPoint *point = followed ? pointer->pointById(pointId()) : &pointer->point(0);
        if (point)
            m_range->trackPointer(point->position());
    }
    if (watched == control() && type == QEvent::KeyPress)
        m_range->showFocus(true);
    const QPointer<RangeSliderMotion> alive(m_range);
    const bool filtered = SliderInput::eventFilter(watched, event);
    if (!alive || !touch || followed || !isBusy())
        return filtered;
    // A finger came down: the thumb nearest to it is pressed from now on, as a Slider is
    event->accept();
    watch(static_cast<QPointerEvent *>(event)->pointingDevice());
    m_range->showFocus(false);
    m_range->pressNearest(m_press.x());
    return true;
}

// A press that chose no thumb may go to another item, a Flickable or a handler, and the
// template, which is not pressed, says nothing then. The device does
// (QPointingDevice::grabChanged()).
void RangeSliderInput::watch(const QPointingDevice *device)
{
    QObject::disconnect(m_watch);
    if (!device)
        return;
    m_watch = QObject::connect(device, &QPointingDevice::grabChanged, m_range,
                               [this](QObject *grabber, QPointingDevice::GrabTransition transition,
                                      const QPointerEvent *, const QEventPoint &) {
                                   if (grabber == control() && isFollowing()
                                       && (transition == QPointingDevice::UngrabExclusive
                                           || transition == QPointingDevice::CancelGrabExclusive)) {
                                       m_range->loseUnchosen();
                                   }
                               });
}

bool RangeSliderInput::pressBegan(const QPointF &place)
{
    m_last = place;
    m_told = place;
    return SliderInput::pressBegan(place);
}

void RangeSliderInput::hold()
{
    if (state() != Pressed)
        return;
    if (m_range->begin(m_press.x()))
        tell(m_press, false);
}

bool RangeSliderInput::dragBegan(const QPointF &place)
{
    m_last = place;
    if (m_range->isInteracting())
        return false;
    // _handleDragStart (range_slider.dart:1641-1643)
    if (m_range->begin(place.x())) {
        m_told = place;
        tell(place, false);
    } else {
        m_range->losePress();
    }
    return false;
}

void RangeSliderInput::update(const QPointF &place, bool last)
{
    const double movement = place.x() - m_last.x();
    const bool moved = place != m_last;
    m_last = place;
    if (!m_range->isInteracting() && !m_range->beginAlong(place.x(), movement)) {
        if (last)
            m_range->endUnused();
        return;
    }
    // a release without a move of its own changes nothing
    if (moved)
        m_told = { m_range->apart(place.x()), place.y() };
    tell(m_told, last);
}

bool RangeSliderInput::dragMoved(const QPointF &place)
{
    update(place, false);
    return false;
}

bool RangeSliderInput::tapEnded(const QPointF &)
{
    if (m_range->isInteracting() || m_range->begin(m_press.x()))
        tell(m_press, true);
    else
        m_range->endUnused();
    return false;
}

bool RangeSliderInput::dragEnded(const QPointF &place)
{
    update(place, true);
    return false;
}

void RangeSliderInput::mousePressed(QPointerEvent *event, const QPointF &place)
{
    event->accept();
    // as the template does (Qt 6.11.3: QQuickRangeSlider::mousePressEvent())
    m_mouseKept = true;
    control()->setKeepMouseGrab(true);
    watch(event->pointingDevice());
    m_press = place;
    m_last = place;
    m_told = place;
    m_range->showFocus(true);
    if (m_range->begin(place.x()))
        tell(place, false);
}

void RangeSliderInput::mouseMoved(QPointerEvent *event, const QPointF &place, bool last)
{
    event->accept();
    if (last) {
        m_mouseKept = false;
        control()->setKeepMouseGrab(false);
    }
    update(place, last);
}

} // namespace Material3
