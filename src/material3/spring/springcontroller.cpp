// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// springcontroller.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: AC is flutter: animation/animation_controller.dart.

#include "springcontroller.h"

#include <QtCore/QtAssert>

#include <cmath>

namespace Material3 {

namespace {

// The source counts the time of a tick in microseconds and gives the simulation seconds
// (AC:412-414, 936-937); the clock here counts milliseconds
constexpr double millisecondsPerSecond = 1000.0;

} // namespace

double SpringController::velocity() const
{
    if (!m_simulation) // AC:409-411
        return 0.0;
    return m_simulation->dx(m_elapsed / millisecondsPerSecond); // AC:412-414
}

void SpringController::animateTo(double target)
{
    // before stop(), which takes the simulation (see the header)
    animateTo(target, velocity());
}

void SpringController::animateTo(double target, double velocity)
{
    stop(); // AC:827
    m_target = target;
    // the guard (see the header); written so that what is not a number is no spring either
    if (!(spring.mass() > 0.0) || !(spring.stiffness() > 0.0)) {
        finishAtTarget();
        return;
    }
    // _startSimulation (AC:856-860), without the bounds
    m_simulation.emplace(spring, m_value, target, velocity, snapToEnd);
    m_elapsed = 0.0;
    m_value = m_simulation->x(0.0);
    if (!std::isfinite(m_value) || !std::isfinite(m_simulation->dx(0.0)))
        finishAtTarget();
}

void SpringController::finishAtTarget()
{
    stop();
    m_value = m_target;
}

void SpringController::stop()
{
    m_simulation.reset(); // AC:892-893
}

void SpringController::setValue(double value)
{
    stop();
    m_value = value;
    m_target = value;
}

void SpringController::advance(double milliseconds)
{
    // the source asserts the same of the time since the start (AC:938)
    Q_ASSERT(milliseconds >= 0.0);
    if (!m_simulation)
        return;
    // _tick (AC:934-945), without the bounds
    m_elapsed += milliseconds;
    const double seconds = m_elapsed / millisecondsPerSecond;
    m_value = m_simulation->x(seconds);
    // the guard (see the header): a velocity that is no number is never near 0
    if (!std::isfinite(m_value) || !std::isfinite(m_simulation->dx(seconds)))
        finishAtTarget();
    else if (m_simulation->isDone(seconds))
        stop();
}

} // namespace Material3
