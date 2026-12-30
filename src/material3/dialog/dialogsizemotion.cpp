// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see dialogsizemotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License. The way by a spring is that of Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3, DatePicker.kt).
// Copyright 2022 The Android Open Source Project. Used under the Apache License, Version 2.0. See
// THIRD_PARTY_NOTICES.md for both. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "dialogsizemotion.h"

#include "motion/easings.h"
#include "spring/springcontroller.h"
#include "spring/springs.h"

#include <QtCore/QPointer>

#include <utility>

namespace Material3 {

// _dialogSizeAnimationDuration (date_picker.dart:52, time_picker.dart:45)
static constexpr double duration = 200.0;
// Curves.easeIn (flutter: animation/curves.dart:1529)
static constexpr Cubic easeIn { 0.42, 0.0, 1.0, 1.0 };

struct DialogSizeMotion::Sides
{
    explicit Sides(const SpringDescription &spring) : width(spring), height(spring)
    {
        width.snapToEnd = true;
        height.snapToEnd = true;
    }

    SpringController width;
    SpringController height;
};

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
    } else if (m_complete && m_spring) {
        // the way of the moment ends here: a spring hands its velocity on
        auto springs = std::make_unique<Sides>(*m_spring);
        springs->width.setValue(m_size.width());
        springs->height.setValue(m_size.height());
        springs->width.animateTo(target.width(), m_springs ? m_springs->width.velocity() : 0.0);
        springs->height.animateTo(target.height(), m_springs ? m_springs->height.velocity() : 0.0);
        m_controller.setValue(1.0);
        m_springs = std::move(springs);
        MotionClock::run(this);
        tellMoving();
    } else if (m_complete) {
        m_springs.reset();
        m_from = m_size;
        m_controller.setValue(0.0);
        m_controller.run(true);
        MotionClock::run(this);
        tellMoving();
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

void DialogSizeMotion::beginChange()
{
    m_spring = Springs::expressiveSpring(this, Springs::DefaultSpatial);
}

void DialogSizeMotion::endChange()
{
    m_spring.reset();
}

void DialogSizeMotion::land()
{
    m_spring.reset();
    m_springs.reset();
    m_controller.setValue(1.0);
    const QPointer<DialogSizeMotion> alive(this);
    setSize(m_target);
    if (alive)
        tellMoving();
}

void DialogSizeMotion::tellMoving()
{
    const bool moving = isRunning();
    if (m_moving == moving)
        return;
    m_moving = moving;
    emit movingChanged();
}

void DialogSizeMotion::componentComplete()
{
    m_complete = true;
    land();
}

void DialogSizeMotion::advance(double milliseconds)
{
    const QPointer<DialogSizeMotion> alive(this);
    if (m_springs) {
        m_springs->width.advance(milliseconds);
        m_springs->height.advance(milliseconds);
        const QSizeF size(m_springs->width.value(), m_springs->height.value());
        if (!m_springs->width.isRunning() && !m_springs->height.isRunning())
            m_springs.reset();
        setSize(size);
    } else {
        m_controller.advance(milliseconds);
        // at the end the target itself, whatever is lost in the sum
        setSize(m_controller.running
                        ? m_from + (m_target - m_from) * easeIn.transform(m_controller.value)
                        : m_target);
    }
    // a handler may have sent it on another way
    if (alive)
        tellMoving();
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
