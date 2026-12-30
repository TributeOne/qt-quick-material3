// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see dialogsizemotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "dialogsizemotion.h"

#include "motion/easings.h"

#include <QtCore/QPointer>

namespace Material3 {

// _dialogSizeAnimationDuration (date_picker.dart:52, time_picker.dart:45)
static constexpr double duration = 200.0;
// Curves.easeIn (flutter: animation/curves.dart:1529)
static constexpr Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };

DialogSizeMotion::DialogSizeMotion(QObject *parent)
    : QObject(parent)
    , m_controller(duration)
{
}

DialogSizeMotion::~DialogSizeMotion() = default;

void DialogSizeMotion::setTarget(const QSizeF &target)
{
    if (m_target == target)
        return;
    m_target = target;
    const QPointer<DialogSizeMotion> alive(this);
    if (m_complete && !m_shown) {
        land();
    } else if (m_complete) {
        m_from = m_size;
        m_controller.setValue(0.0);
        m_controller.run(true);
        MotionClock::run(this);
    }
    if (alive)
        emit targetChanged();
}

void DialogSizeMotion::setShown(bool shown)
{
    if (m_shown == shown)
        return;
    m_shown = shown;
    emit shownChanged();
}

void DialogSizeMotion::land()
{
    m_controller.setValue(1.0);
    setSize(m_target);
}

void DialogSizeMotion::componentComplete()
{
    m_complete = true;
    land();
}

void DialogSizeMotion::advance(double milliseconds)
{
    m_controller.advance(milliseconds);
    if (!m_controller.running) {
        // the target itself, whatever is lost in the sum
        setSize(m_target);
        return;
    }
    setSize(m_from + (m_target - m_from) * easeIn.transform(m_controller.value));
}

// Both sides are there before either is told
void DialogSizeMotion::setSize(const QSizeF &size)
{
    const bool wider = m_size.width() != size.width();
    const bool higher = m_size.height() != size.height();
    m_size = size;
    const QPointer<DialogSizeMotion> alive(this);
    if (wider)
        emit widthChanged();
    if (higher && alive)
        emit heightChanged();
}

} // namespace Material3
