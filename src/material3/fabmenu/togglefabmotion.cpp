// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, see
// togglefabmotion.h. Copyright 2024 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: FM is compose material3: FloatingActionButtonMenu.kt.

#include "togglefabmotion.h"

#include "motion/itemseen.h"
#include "spring/springs.h"

#include <QtQuick/QQuickItem>
#include <QtCore/QPointer>

namespace Material3 {

ToggleFabMotion::ToggleFabMotion(QObject *parent) : QObject(parent) { }

ToggleFabMotion::~ToggleFabMotion() = default;

void ToggleFabMotion::componentComplete()
{
    m_complete = true;
}

void ToggleFabMotion::setChecked(bool checked)
{
    if (m_checked == checked)
        return;
    const bool wasRunning = isMoving();
    m_checked = checked;
    const double target = checked ? 1.0 : 0.0; // FM:458
    const auto *item = qobject_cast<const QQuickItem *>(parent());
    if (!m_complete || (item && !isSeen(item))) {
        if (m_spring)
            m_spring->setValue(target);
    } else {
        // MotionSchemeKeyTokens.FastSpatial (FM:460)
        const SpringDescription spring =
                Springs::spring(Springs::motionScheme(this), Springs::FastSpatial);
        if (!m_spring) {
            m_spring.emplace(spring, checked ? 0.0 : 1.0);
            m_spring->snapToEnd = true;
        }
        m_spring->spring = spring;
        // from where it is, with the velocity it has (see the header)
        m_spring->animateTo(target);
        if (m_spring->isRunning())
            MotionClock::run(this);
    }
    const QPointer<ToggleFabMotion> alive(this);
    emit checkedChanged();
    if (alive)
        emit progressChanged();
    if (alive && wasRunning != isMoving())
        emit runningChanged();
}

void ToggleFabMotion::advance(double milliseconds)
{
    // the clock goes through its clients once more after one was stopped
    if (!m_spring || !m_spring->isRunning())
        return;
    m_spring->advance(milliseconds);
    // the signals last: a handler may destroy this object (motion/motionclock.h)
    const bool stopped = !m_spring->isRunning();
    const QPointer<ToggleFabMotion> alive(this);
    emit progressChanged();
    if (alive && stopped)
        emit runningChanged();
}

bool ToggleFabMotion::isRunning() const
{
    return isMoving();
}

} // namespace Material3
