// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, from
// Compose Foundation 1.12.0 and from Compose Animation Core 1.12.0, see cornershapemotion.h.
// Copyright 2024 The Android Open Source Project. Copyright 2020 The Android Open Source
// Project. Copyright 2019 The Android Open Source Project. Used under the Apache License,
// Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of
// this project (BSD-3-Clause, see LICENSE).
//
// Short references: as in cornershapemotion.h.

#include "cornershapemotion.h"

#include <algorithm>

namespace Material3 {

std::array<double, 4> CornerShape::radiiIn(double width, double height) const
{
    const double shortest = std::max(0.0, std::min(width, height));
    double ts = std::max(0.0, topStart.in(shortest));
    double te = std::max(0.0, topEnd.in(shortest));
    double be = std::max(0.0, bottomEnd.in(shortest));
    double bs = std::max(0.0, bottomStart.in(shortest));
    if (ts + bs > shortest) { // CB:53-57
        const double scale = shortest / (ts + bs);
        ts *= scale;
        bs *= scale;
    }
    if (te + be > shortest) { // CB:58-62
        const double scale = shortest / (te + be);
        te *= scale;
        be *= scale;
    }
    return { ts, te, be, bs };
}

// AnimatedShapeState: both shapes the first one, the progress 1 (AS:51-53)
CornerShapeMotion::CornerShapeMotion(const CornerShape &shape)
    : m_start(shape)
    , m_target(shape)
    , m_progress(SpringDescription(), 1.0)
{
    m_progress.snapToEnd = true;
}

// animateToShape (AS:81-121)
void CornerShapeMotion::animateTo(const CornerShape &shape, const SpringDescription &spring)
{
    if (m_target == shape) // AS:82
        return;
    m_progress.spring = spring;
    if (shape == m_start) {
        // turned round before it was there (AS:84-95), from rest: the way before was
        // cancelled, which left the progress without a velocity (AN:324-326, 354-357; see the
        // header)
        const double progress = m_progress.value();
        m_start = m_target;
        m_target = shape;
        m_progress.setValue(1.0 - progress);
        m_progress.animateTo(1.0);
        return;
    }
    // from what is shown, which at an end of the way is that end itself (AS:96-120)
    const double progress = m_progress.value();
    if (progress == 1.0)
        m_start = m_target;
    else if (progress != 0.0)
        m_start = CornerShape::lerp(m_start, m_target, progress);
    m_target = shape;
    m_progress.setValue(0.0);
    m_progress.animateTo(1.0);
}

void CornerShapeMotion::jumpTo(const CornerShape &shape)
{
    m_start = shape;
    m_target = shape;
    m_progress.setValue(1.0);
}

// getMorphedShape (AS:66-79)
CornerShape CornerShapeMotion::shown() const
{
    // at rest the shape itself, not what the arithmetic makes of it
    if (m_progress.value() == 1.0)
        return m_target;
    return CornerShape::lerp(m_start, m_target, m_progress.value());
}

} // namespace Material3
