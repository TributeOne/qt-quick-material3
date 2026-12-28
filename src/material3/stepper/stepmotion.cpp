// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see stepmotion.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "stepmotion.h"

#include "color/colormath.h"

#include <algorithm>

namespace Material3 {

QColor StepColor::shown() const
{
    return isRunning() ? mixColors(m_from, m_to, m_curve.transform(m_time / duration)) : m_to;
}

void StepColor::goTo(const QColor &color)
{
    if (m_to == color)
        return;
    m_from = shown();
    m_to = color;
    m_time = 0.0;
}

void StepColor::show(const QColor &color)
{
    m_to = color;
    m_time = duration;
}

void StepColor::advance(double milliseconds)
{
    m_time = std::min(duration, m_time + milliseconds);
}

double StepHeight::layOut(double content)
{
    const bool another = content != m_to;
    if (another && m_changedNow) {
        // a later round of the same frame
        if (m_state == Unstable)
            m_from = content;
        m_to = content;
        return shown();
    }
    switch (m_state) {
    case Stable:
        if (another) {
            m_from = shown();
            m_to = content;
            restart();
            m_state = Changed;
        }
        break;
    case Changed:
    case Unstable:
        if (another) {
            m_from = m_to = content;
            restart();
            m_state = Unstable;
        } else if (!m_changedNow) {
            if (m_state == Unstable)
                m_running = false;
            m_state = Stable;
        }
        break;
    }
    return shown();
}

void StepHeight::settle(double content)
{
    m_from = m_to = content;
    m_time = duration;
    m_state = Stable;
    m_running = false;
    m_changedNow = false;
}

double StepHeight::shown() const
{
    // Curves.fastOutSlowIn (flutter: animation/curves.dart:1867)
    return m_from + (m_to - m_from) * Easings::legacy.transform(m_time / duration);
}

void StepHeight::advance(double milliseconds)
{
    m_changedNow = false;
    if (!m_running)
        return;
    m_time = std::min(duration, m_time + milliseconds);
    m_running = m_time < duration;
}

void StepHeight::restart()
{
    m_time = 0.0;
    m_running = true;
    m_changedNow = true;
}

} // namespace Material3
