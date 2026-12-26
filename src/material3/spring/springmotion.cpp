// SPDX-License-Identifier: BSD-3-Clause
#include "springmotion.h"

#include <QtCore/QPointer>

namespace Material3 {

SpringMotion::SpringMotion(QObject *parent) : QObject(parent)
{
    m_controller.snapToEnd = true;
}

SpringMotion::~SpringMotion() = default;

int SpringMotion::restTime(const SpringDescription &spring, double from, double to,
                           double velocity)
{
    if (!(spring.mass() > 0.0) || !(spring.stiffness() > 0.0))
        return 0;
    const SpringSimulation simulation(spring, from, to, velocity);
    for (int milliseconds = 0; milliseconds < longestRestTime; ++milliseconds) {
        if (simulation.isDone(milliseconds / 1000.0))
            return milliseconds;
    }
    return longestRestTime;
}

int SpringMotion::passTime(const SpringDescription &spring, double from, double to,
                           double velocity)
{
    const int rest = restTime(spring, from, to, velocity);
    if (rest == 0 || from == to)
        return rest;
    const SpringSimulation simulation(spring, from, to, velocity);
    const bool below = from < to;
    for (int milliseconds = 0; milliseconds < rest; ++milliseconds) {
        const double x = simulation.x(milliseconds / 1000.0);
        if (below ? x >= to : x <= to)
            return milliseconds;
    }
    return rest;
}

void SpringMotion::setSpring(const SpringDescription &spring)
{
    if (m_controller.spring == spring)
        return;
    m_controller.spring = spring;
    emit springChanged();
}

void SpringMotion::setValue(qreal value)
{
    const double before = m_controller.value();
    const double target = m_controller.target();
    const bool running = m_controller.isRunning();
    m_controller.setValue(value);
    tell(before, target, running);
}

void SpringMotion::setSnapToEnd(bool snapToEnd)
{
    if (m_controller.snapToEnd == snapToEnd)
        return;
    m_controller.snapToEnd = snapToEnd;
    emit snapToEndChanged();
}

void SpringMotion::setStopAtEnd(bool stopAtEnd)
{
    if (m_stopAtEnd == stopAtEnd)
        return;
    m_stopAtEnd = stopAtEnd;
    emit stopAtEndChanged();
}

void SpringMotion::animateTo(qreal target)
{
    animateTo(target, m_controller.velocity());
}

void SpringMotion::animateTo(qreal target, qreal velocity)
{
    const double before = m_controller.value();
    const double targetBefore = m_controller.target();
    const bool running = m_controller.isRunning();
    m_controller.animateTo(target, velocity);
    m_stopsAtEnd = m_stopAtEnd;
    m_fromBelow = m_controller.value() < target;
    if (m_controller.isRunning())
        MotionClock::run(this);
    // a way that the guard ended at once is over (see the header)
    if (tell(before, targetBefore, running) && !m_controller.isRunning())
        emit finished();
}

void SpringMotion::stop()
{
    const bool running = m_controller.isRunning();
    m_controller.stop();
    tell(m_controller.value(), m_controller.target(), running);
}

int SpringMotion::restTime(qreal from, qreal to, qreal velocity) const
{
    return restTime(m_controller.spring, from, to, velocity);
}

int SpringMotion::passTime(qreal from, qreal to, qreal velocity) const
{
    return passTime(m_controller.spring, from, to, velocity);
}

void SpringMotion::advance(double milliseconds)
{
    // the clock goes through its clients once more after one was stopped or written
    if (!m_controller.isRunning())
        return;
    const double before = m_controller.value();
    m_controller.advance(milliseconds);
    // there, or carried beyond by this step: on the end, at rest (stopAtEnd)
    // also when the spring is done with this step: without snapToEnd it then lies within
    // the tolerance of its end, on either side
    if (m_stopsAtEnd
        && (m_fromBelow ? m_controller.value() >= m_controller.target()
                        : m_controller.value() <= m_controller.target())) {
        m_controller.setValue(m_controller.target());
    }
    // what was told may have sent it on its way again, or have destroyed it
    if (tell(before, m_controller.target(), true) && !m_controller.isRunning())
        emit finished();
}

bool SpringMotion::isRunning() const
{
    return m_controller.isRunning();
}

bool SpringMotion::tell(double value, double target, bool running)
{
    // What is to be told is decided before the first signal: a handler may change the
    // number, and it may destroy this object, in the tick of the clock too
    // (motion/motionclock.h)
    const bool targetChanges = m_controller.target() != target;
    // the velocity changes with every step of a way, and with its begin and its end
    const bool valueChanges = m_controller.value() != value || m_controller.isRunning() || running;
    const bool runningChanges = m_controller.isRunning() != running;
    const QPointer<SpringMotion> alive(this);
    if (targetChanges)
        emit targetChanged();
    if (alive && valueChanges)
        emit valueChanged();
    if (alive && runningChanges)
        emit runningChanged();
    return alive;
}

} // namespace Material3
