// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): see
// animationcontroller.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "animationcontroller.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

void AnimationController::run(bool forward)
{
    m_forward = forward;
    const double target = forward ? 1.0 : 0.0;
    m_left = duration * std::abs(target - value);
    running = m_left > 0.0;
    if (running)
        setStatus(forward ? Forward : Reverse);
    else
        setStatus(forward ? Completed : Dismissed);
}

void AnimationController::setValue(double newValue)
{
    running = false;
    value = std::clamp(newValue, 0.0, 1.0);
    if (value == 0.0)
        setStatus(Dismissed);
    else if (value == 1.0)
        setStatus(Completed);
    else
        setStatus(m_forward ? Forward : Reverse);
}

void AnimationController::advance(double milliseconds)
{
    if (!running)
        return;
    m_left -= milliseconds;
    // a share of the duration is not exactly whole
    if (m_left < 1e-6) {
        running = false;
        value = m_forward ? 1.0 : 0.0;
        setStatus(m_forward ? Completed : Dismissed);
        return;
    }
    const double left = m_left / duration;
    value = m_forward ? 1.0 - left : left;
}

void AnimationController::setStatus(Status newStatus)
{
    status = newStatus;
    if (status == Dismissed || status == Completed)
        m_curve = Dismissed;
    else if (m_curve == Dismissed)
        m_curve = status;
}

bool AnimationController::usesReverseCurve() const
{
    return m_curve == Reverse;
}

} // namespace Material3
