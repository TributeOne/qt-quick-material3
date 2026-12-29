// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see scrollfling.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references as in scrollfling.h.

#include "scrollfling.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

void ScrollFling::press(qint64 milliseconds, double position)
{
    m_samples.clear();
    move(milliseconds, position);
}

void ScrollFling::move(qint64 milliseconds, double position)
{
    m_samples.append({ milliseconds, position });
    if (m_samples.size() > historySize)
        m_samples.removeFirst();
}

void ScrollFling::withdraw()
{
    if (!m_samples.isEmpty())
        m_samples.removeLast();
}

// VelocityTracker.getVelocityEstimate() (GT:189-255)
ScrollFling::Estimate ScrollFling::fit() const
{
    const Sample &newest = m_samples.constLast();
    // sums over the samples: x the time before the newest, y the way to it
    double n = 0, x = 0, xx = 0, xxx = 0, xxxx = 0, y = 0, xy = 0, xxy = 0;
    double way = 0.0;
    qint64 after = newest.time;
    for (auto sample = m_samples.crbegin(); sample != m_samples.crend(); ++sample) {
        if (newest.time - sample->time > horizon || std::abs(sample->time - after) > stoppedTime)
            break;
        after = sample->time;
        const double t = double(sample->time - newest.time);
        const double place = sample->position - newest.position;
        way = -place;
        n += 1;
        x += t;
        xx += t * t;
        xxx += t * t * t;
        xxxx += t * t * t * t;
        y += place;
        xy += t * place;
        xxy += t * t * place;
    }
    if (n < minSampleSize)
        return { 0.0, way };
    // the normal equations without the constant, times n: whole numbers in the times
    const double a = n * xx - x * x;
    const double b = n * xxx - x * xx;
    const double c = n * xxxx - xx * xx;
    const double determinant = a * c - b * b;
    if (determinant == 0.0)
        return { 0.0, way };
    const double slope = ((n * xy - x * y) * c - (n * xxy - xx * y) * b) / determinant;
    return { slope * 1000.0, way };
}

// _previousVelocityAt() (GT:328-347): the way to a sample, counted from the newest, from the one
// before it
double ScrollFling::velocityBefore(qsizetype fromLast) const
{
    const qsizetype end = m_samples.size() - 1 - fromLast;
    if (end < 1)
        return 0.0;
    const Sample &from = m_samples.at(end - 1);
    const Sample &to = m_samples.at(end);
    const qint64 time = to.time - from.time;
    return time > 0 ? (to.position - from.position) * 1000.0 / double(time) : 0.0;
}

double ScrollFling::release(qint64 sinceLastSample) const
{
    if (m_samples.isEmpty() || sinceLastSample > stoppedTime)
        return 0.0;
    Estimate estimate { 0.0, m_samples.constLast().position - m_samples.constFirst().position };
    switch (m_platform) {
    case Android:
        estimate = fit();
        break;
    case IOS: // GT:366-369
        estimate.velocity = velocityBefore(2) * 0.6 + velocityBefore(1) * 0.35
                + velocityBefore(0) * 0.05;
        break;
    case MacOS: // GT:436-439
        estimate.velocity = velocityBefore(2) * 0.15 + velocityBefore(1) * 0.65
                + velocityBefore(0) * 0.2;
        break;
    }
    const auto [velocity, way] = estimate;
    if (!(std::abs(velocity) > leastVelocity(m_platform)) || !(std::abs(way) > leastWay))
        return 0.0;
    return std::clamp(velocity, -mostVelocity(m_platform), mostVelocity(m_platform));
}

} // namespace Material3
