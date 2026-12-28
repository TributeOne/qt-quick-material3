// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see sliderinput.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "sliderinput.h"
#include "slidermotionbase.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QMouseEvent>
#include <QtGui/QPointingDevice>
#include <QtCore/QPointer>

namespace Material3 {

// The device of the events that tell the template of a finger. An event of a mouse writes its
// place into its device (Qt 6.11.3: QSinglePointEvent::QSinglePointEvent()), so it cannot be
// the mouse of the system, nor the touch screen that is being touched.
static const QPointingDevice *fingerDevice()
{
    static const QPointer<QPointingDevice> device = new QPointingDevice(
            QStringLiteral("slider"), 0, QInputDevice::DeviceType::TouchScreen,
            QPointingDevice::PointerType::Finger, QInputDevice::Capability::Position, 1, 0,
            QString(), QPointingDeviceUniqueId(), qGuiApp);
    return device;
}

SliderInput::SliderInput(SliderMotionBase *motion) : m_motion(motion) { }

void SliderInput::abort()
{
    m_mouse = false;
    DragFilter::abort();
}

bool SliderInput::eventFilter(QObject *watched, QEvent *event)
{
    if (watched != control() || m_delivering)
        return false;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::MouseButtonRelease:
        return filterMouse(static_cast<QPointerEvent *>(event));
    case QEvent::Wheel:
        return filterWheel(event);
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
        // one pointer at a time
        if (m_mouse) {
            event->ignore();
            return true;
        }
        break;
    case QEvent::KeyRelease:
        // the template takes any key let go for the end of a press (Qt 6.11.3:
        // QQuickSlider::keyReleaseEvent())
        if (m_mouse || isBusy()) {
            event->ignore();
            return true;
        }
        break;
    default:
        break;
    }
    return DragFilter::eventFilter(watched, event);
}

bool SliderInput::filterMouse(QPointerEvent *event)
{
    const bool left = static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton;
    const QPointF place = event->point(0).position();
    if (event->type() == QEvent::MouseButtonPress) {
        // The HoverSensor makes the control accept every button, and the template takes each
        // for the left one
        if (!left || isBusy()) {
            event->ignore();
            return true;
        }
        m_mouse = true;
        m_motion->trackPointer(place);
        mousePressed(event, place);
        return true;
    }
    if (!m_mouse) {
        event->ignore();
        return true;
    }
    m_motion->trackPointer(place);
    const bool last = event->type() == QEvent::MouseButtonRelease;
    if (last && !left) {
        // another button let go says nothing about this press
        event->accept();
        return true;
    }
    if (last)
        m_mouse = false;
    mouseMoved(event, place, last);
    return true;
}

void SliderInput::mousePressed(QPointerEvent *event, const QPointF &place)
{
    m_motion->beginInteraction(place.x());
    deliver(event, place.x(), false);
}

void SliderInput::mouseMoved(QPointerEvent *event, const QPointF &place, bool last)
{
    deliver(event, place.x(), last);
}

// The template changes the value with a wheel when an app sets wheelEnabled: a step
bool SliderInput::filterWheel(QEvent *event)
{
    const QPointer<SliderMotionBase> motion(m_motion);
    const QVariant before = control()->property("value");
    m_delivering = true;
    QCoreApplication::sendEvent(control(), event);
    if (!motion)
        return true;
    m_delivering = false;
    if (control()->property("value") != before)
        m_motion->endStep();
    return true;
}

// Gives the event to the template while the motion knows that the change is the user's. The
// end of the interaction is told after all the template tells.
void SliderInput::deliver(QEvent *event, qreal x, bool last)
{
    const QPointer<SliderMotionBase> motion(m_motion);
    m_motion->beginDelivery(x, last);
    m_delivering = true;
    QCoreApplication::sendEvent(control(), event);
    // the app may have destroyed the slider
    if (!motion)
        return;
    m_delivering = false;
    m_motion->endDelivery();
}

// The template's own way with a finger goes by the finger's place alone and begins its drag at
// another distance (Qt 6.11.3: QQuickSlider::touchEvent(), QQuickRangeSlider::touchEvent()).
void SliderInput::tell(const QPointF &place, bool last)
{
    const QPointF scene = control()->mapToScene(place);
    QMouseEvent event(last ? QEvent::MouseButtonRelease : QEvent::MouseMove, place, scene,
                      control()->mapToGlobal(place), last ? Qt::LeftButton : Qt::NoButton,
                      last ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier, fingerDevice());
    deliver(&event, place.x(), last);
}

void SliderInput::hold()
{
    if (state() != Pressed)
        return;
    m_motion->beginInteraction(m_press.x());
    tell(m_press, false);
}

bool SliderInput::pressBegan(const QPointF &place)
{
    m_press = place;
    m_shift = 0.0;
    m_motion->beginPress();
    return true;
}

void SliderInput::tapLost()
{
    m_motion->losePress();
}

bool SliderInput::dragBegan(const QPointF &place)
{
    if (m_motion->isInteracting()) {
        m_shift = m_press.x() - place.x();
        return false;
    }
    m_motion->beginInteraction(place.x());
    tell(place, false);
    return false;
}

bool SliderInput::dragMoved(const QPointF &place)
{
    tell({ place.x() + m_shift, place.y() }, false);
    return false;
}

bool SliderInput::tapEnded(const QPointF &)
{
    if (!m_motion->isInteracting())
        m_motion->beginInteraction(m_press.x());
    tell(m_press, true);
    return false;
}

bool SliderInput::dragEnded(const QPointF &place)
{
    tell({ place.x() + m_shift, place.y() }, true);
    return false;
}

bool SliderInput::strayEnded()
{
    if (m_motion->isInteracting())
        tell(m_press, true);
    return false;
}

} // namespace Material3
