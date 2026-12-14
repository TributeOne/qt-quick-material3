// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library, see pressblocker.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "pressblocker.h"

#include <QtCore/QEvent>

namespace Material3 {

PressBlocker::PressBlocker(QObject *parent) : QObject(parent) { }

void PressBlocker::setTarget(QQuickItem *target)
{
    if (m_target == target)
        return;
    if (m_active)
        release();
    m_target = target;
    if (m_active)
        block();
    emit targetChanged();
}

void PressBlocker::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    if (m_active)
        block();
    else
        release();
    emit activeChanged();
}

void PressBlocker::block()
{
    if (!m_target)
        return;
    if (!m_target->isFocusScope() && m_target->hasFocus())
        m_target->setFocus(false);
    m_touch = m_target->acceptTouchEvents();
    m_target->setAcceptedMouseButtons(Qt::NoButton);
    m_target->setAcceptTouchEvents(false);
    m_target->installEventFilter(this);
}

void PressBlocker::release()
{
    if (!m_target)
        return;
    m_target->removeEventFilter(this);
    // The template's own (qquickabstractbutton.cpp); acceptedMouseButtons() would tell
    // every button where a handler is on the target
    m_target->setAcceptedMouseButtons(Qt::LeftButton);
    m_target->setAcceptTouchEvents(m_touch);
}

bool PressBlocker::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_target) {
        switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonDblClick:
        case QEvent::TouchBegin:
            event->ignore();
            return true;
        default:
            break;
        }
    }
    return QObject::eventFilter(watched, event);
}

} // namespace Material3
