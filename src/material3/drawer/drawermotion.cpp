// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see drawermotion.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs open and close the drawer, from Material's library
// for Jetpack Compose, see drawermotion.h. Copyright 2021 The Android Open Source Project. Used
// under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all
// changes are part of this project (BSD-3-Clause, see LICENSE).

#include "drawermotion.h"

#include "spring/springs.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

namespace {

// No way takes longer; a spring that gives no numbers ends here too
constexpr int longestWay = 10000;

} // namespace

// A fling is kept between the ends (flutter: animation/animation_controller.dart:860); a spring
// that closes has nothing to show beyond closed, but may begin beyond open
double DrawerMotion::Way::at(double time) const
{
    const double x = simulation.x(time);
    if (fling)
        return std::clamp(x, 0.0, 1.0);
    return end == 0.0 ? std::max(x, 0.0) : x;
}

bool DrawerMotion::Way::isOver(double time) const
{
    const double x = simulation.x(time);
    if (!std::isfinite(x))
        return true;
    // the end of the way, which a fling passes on its way to its own end
    if (fling)
        return end == 0.0 ? x <= 0.0 : x >= 1.0;
    return simulation.isDone(time) || (end == 0.0 && x <= 0.0);
}

DrawerMotion::DrawerMotion(QObject *parent) : QObject(parent) { }

DrawerMotion::~DrawerMotion() = default;

void DrawerMotion::open()
{
    if (const auto spring = Springs::expressiveSpring(this, Springs::DefaultSpatial))
        this->spring(true, *spring);
    else
        fling(true, 1.0);
    setDrawerOpen(true);
}

void DrawerMotion::close()
{
    if (const auto spring = Springs::expressiveSpring(this, Springs::FastEffects))
        this->spring(false, *spring);
    else
        fling(false, -1.0);
    setDrawerOpen(false);
}

void DrawerMotion::hold()
{
    if (!m_way)
        return;
    m_way.reset();
    // the pointer's between closed and open
    setValue(position());
    emit movingChanged();
}

void DrawerMotion::move(qreal share)
{
    hold();
    setValue(std::clamp(m_value + share, 0.0, 1.0));
    setDrawerOpen(m_value > 0.5);
}

bool DrawerMotion::settle(qreal velocity, qreal width)
{
    if (m_value <= 0.0) { // isDismissed (D:654-656)
        m_way.reset();
        m_duration = 0; // of the way before it, which nothing may wait for
        setValue(0.0);
        setDrawerOpen(false);
        emit movingChanged();
        return false;
    }
    const double visualVelocity = width > 0.0 ? velocity / width : 0.0;
    const bool flung = std::abs(velocity) >= minFlingVelocity && width > 0.0;
    const bool opens = flung ? visualVelocity > 0.0 : m_value >= 0.5;
    fling(opens, flung ? visualVelocity : opens ? 1.0 : -1.0);
    setDrawerOpen(opens);
    return opens;
}

void DrawerMotion::reset()
{
    const bool moved = m_way.has_value();
    m_way.reset();
    setValue(0.0);
    setDrawerOpen(false);
    if (moved)
        emit movingChanged();
}

void DrawerMotion::write(QObject *drawer, const QString &property, const QVariant &value)
{
    if (drawer)
        drawer->setProperty(property.toUtf8().constData(), value);
}

void DrawerMotion::fling(bool opening, double velocity)
{
    const double end = opening ? 1.0 : 0.0;
    begin({ SpringSimulation(flingSpring, m_value,
                             opening ? 1.0 + flingTolerance : -flingTolerance, velocity),
            end, true });
}

void DrawerMotion::spring(bool opening, const SpringDescription &spring)
{
    const double end = opening ? 1.0 : 0.0;
    begin({ SpringSimulation(spring, m_value, end, velocity()), end, false });
}

void DrawerMotion::begin(const Way &way)
{
    m_duration = 0;
    while (m_duration < longestWay && !way.isOver(m_duration / 1000.0))
        ++m_duration;
    m_elapsed = 0.0;
    if (m_duration == 0) {
        m_way.reset();
        setValue(way.end);
    } else {
        m_way = way;
        MotionClock::run(this);
    }
    emit movingChanged();
}

double DrawerMotion::velocity() const
{
    return m_way ? m_way->simulation.dx(m_elapsed) : 0.0;
}

void DrawerMotion::setValue(double value)
{
    if (m_value == value)
        return;
    m_value = value;
    emit valueChanged();
}

void DrawerMotion::setDrawerOpen(bool open)
{
    if (m_drawerOpen == open)
        return;
    m_drawerOpen = open;
    emit drawerOpenChanged();
}

void DrawerMotion::advance(double milliseconds)
{
    // the clock goes through its clients once more after one was held
    if (!m_way)
        return;
    m_elapsed += milliseconds / 1000.0;
    if (m_way->isOver(m_elapsed) || m_elapsed * 1000.0 >= m_duration) {
        const double end = m_way->end;
        m_way.reset();
        setValue(end);
        // what was told may have begun another way
        if (!m_way)
            emit movingChanged();
        return;
    }
    setValue(m_way->at(m_elapsed));
}

} // namespace Material3
