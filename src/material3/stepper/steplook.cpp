// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see steplook.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "steplook.h"

#include "stepperframe.h"

#include <algorithm>

namespace Material3 {

StepLook::StepLook(QObject *parent) : QObject(parent) { }

StepLook::~StepLook()
{
    if (m_frame)
        m_frame->removeLook(this);
}

double StepLook::firstOpacity(double value)
{
    return 1.0 - Easings::legacy.transform(std::clamp(value / 0.6, 0.0, 1.0));
}

double StepLook::secondOpacity(double value)
{
    return Easings::legacy.transform(std::clamp((value - 0.4) / 0.6, 0.0, 1.0));
}

void StepLook::setFrame(StepperFrame *frame)
{
    if (m_frame == frame)
        return;
    if (m_frame)
        m_frame->removeLook(this);
    m_frame = frame;
    if (m_frame)
        m_frame->addLook(this);
    settle();
    emit frameChanged();
}

void StepLook::setStep(Step *step)
{
    if (m_step == step)
        return;
    if (m_step)
        disconnect(m_step, nullptr, this, nullptr);
    m_step = step;
    if (m_step) {
        connect(m_step, &Step::changed, this, [this] {
            if (m_frame)
                m_frame->rebuild();
        });
    }
    settle();
    emit stepChanged();
}

Step::State StepLook::circleState() const
{
    return m_crossFade && m_state == Step::Error ? m_oldState : m_state;
}

Step::State StepLook::triangleState() const
{
    return m_crossFade && m_state != Step::Error ? m_oldState : m_state;
}

QColor StepLook::triangleColor() const
{
    if (m_step && m_step->errorColor().isValid())
        return m_step->errorColor();
    // Colors.red.shade400 and Colors.red (S:119, 118; colors.dart:554, 561)
    return m_frame && m_frame->isDark() ? QColor(0xef, 0x53, 0x50) : QColor(0xf4, 0x43, 0x36);
}

QColor StepLook::markColor() const
{
    // Colors.black87 on the light circle of an active step in the dark theme, else white
    // (S:120-121, 507-509; colors.dart:319)
    return m_frame && m_frame->isDark() && m_active ? QColor(0, 0, 0, 0xdd) : QColor(Qt::white);
}

QColor StepLook::lineColor() const
{
    return m_frame ? m_frame->lineColor(m_active) : QColor();
}

QColor StepLook::ownLineColor() const
{
    return m_step && m_step->connectorColor().isValid() ? m_step->connectorColor() : lineColor();
}

QColor StepLook::circleEnd() const
{
    if (m_step && m_step->color().isValid())
        return m_step->color();
    return m_frame ? m_frame->circleColor(m_active) : QColor();
}

// S:706-752
QColor StepLook::textEnd() const
{
    if (!m_frame)
        return {};
    switch (m_state) {
    case Step::Disabled:
        // Colors.white38 and Colors.black38 (S:123, 122; colors.dart:465, 359)
        return m_frame->isDark() ? QColor(255, 255, 255, 0x62) : QColor(0, 0, 0, 0x61);
    case Step::Error:
        // not the errorColor of a step, which is the triangle's alone (S:718)
        return m_frame->isDark() ? QColor(0xef, 0x53, 0x50) : QColor(0xf4, 0x43, 0x36);
    case Step::Indexed:
    case Step::Editing:
    case Step::Complete:
        break;
    }
    return m_frame->colorScheme().onSurface(); // typography.dart:240-245
}

void StepLook::take()
{
    m_state = m_step ? m_step->state() : Step::Indexed;
    m_active = m_step && m_step->isActive();
}

void StepLook::build()
{
    if (!m_step || !m_complete)
        return;
    const bool wasCrossFade = m_crossFade;
    m_oldState = m_state;
    take();
    m_crossFade = m_state != m_oldState;

    if (m_crossFade && wasCrossFade)
        m_fade.run(m_state == Step::Error);
    else
        m_fade.setValue(m_state == Step::Error ? 1.0 : 0.0);
    // an AnimatedContainer that is another one than before begins with its color
    if (m_crossFade == wasCrossFade)
        m_circle.goTo(circleEnd());
    else
        m_circle.show(circleEnd());
    m_title.goTo(textEnd());
    m_label.goTo(textEnd());

    if (isRunning())
        MotionClock::run(this);
    emit moved();
}

void StepLook::settle()
{
    if (!m_complete)
        return;
    take();
    m_oldState = m_state;
    m_crossFade = false;
    m_fade.setValue(m_state == Step::Error ? 1.0 : 0.0);
    refresh();
}

void StepLook::refresh()
{
    if (!m_complete)
        return;
    m_circle.show(circleEnd());
    m_title.show(textEnd());
    m_label.show(textEnd());
    emit moved();
}

void StepLook::componentComplete()
{
    m_complete = true;
    settle();
}

void StepLook::advance(double milliseconds)
{
    m_fade.advance(milliseconds);
    m_circle.advance(milliseconds);
    m_title.advance(milliseconds);
    m_label.advance(milliseconds);
    emit moved();
}

bool StepLook::isRunning() const
{
    return m_fade.running || m_circle.isRunning() || m_title.isRunning() || m_label.isRunning();
}

} // namespace Material3
