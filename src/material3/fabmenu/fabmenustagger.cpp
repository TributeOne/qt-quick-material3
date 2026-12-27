// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, and from
// Compose Animation Core 1.12.0, see fabmenustagger.h. Copyright 2024 The Android Open Source
// Project. Copyright 2020 The Android Open Source Project. Copyright 2019 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: FM is compose material3: FloatingActionButtonMenu.kt; of compose
// animation core 1.12.0: SE is SpringEstimation.kt, AN Animation.kt, FS FloatAnimationSpec.kt,
// VC VectorConverters.kt, AB Animatable.kt.

#include "fabmenustagger.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Material3 {

namespace {

constexpr double millisecondsPerSecond = 1000.0;

// iterateNewtonsMethod (SE:337-343) until a step is shorter than a millisecond, a hundred
// times at most (SE:206-219, 286-298)
template <typename Function, typename Derivative>
double newton(double t, Function function, Derivative derivative)
{
    double step = std::numeric_limits<double>::max();
    for (int iterations = 0; step > 0.001 && iterations < 100; ++iterations) {
        const double last = t;
        t = t - function(t) / derivative(t);
        step = std::abs(last - t);
    }
    return t;
}

// The larger of the two guesses, or the one that is a number (SE:170-175, 244-249)
double guess(double t1, double t2)
{
    if (!std::isfinite(t1))
        return t2;
    if (!std::isfinite(t2))
        return t1;
    return std::max(t1, t2);
}

// estimateUnderDamped (SE:128-141): where the envelope of the swing is delta
double estimateUnderDamped(double firstRootReal, double firstRootImaginary, double p0, double v0,
                           double delta)
{
    const double r = firstRootReal;
    const double c1 = p0;
    const double c2 = (v0 - r * c1) / firstRootImaginary;
    const double c = std::sqrt(c1 * c1 + c2 * c2);
    return std::log(delta / c) / r;
}

// estimateCriticallyDamped (SE:147-221)
double estimateCriticallyDamped(double firstRootReal, double p0, double v0, double delta)
{
    const double r = firstRootReal;
    const double c1 = p0;
    const double c2 = v0 - r * c1;

    const double t1 = std::log(std::abs(delta / c1)) / r;
    // Lambert's W function for t e^t (SE:160-169)
    const double start = std::log(std::abs(delta / c2));
    double t = start;
    for (int i = 0; i <= 5; ++i)
        t = start - std::log(std::abs(t / r));
    const double t2 = t / r;
    double tCurr = guess(t1, t2);

    // the place where the spring turns, which counts when it lies after the start
    // (SE:177-204)
    const double tInflection = -(r * c1 + c2) / (r * c2);
    const double xInflection =
            c1 * std::exp(r * tInflection) + c2 * tInflection * std::exp(r * tInflection);
    double signedDelta;
    if (std::isnan(tInflection) || tInflection <= 0.0) {
        signedDelta = -delta;
    } else if (tInflection > 0.0 && -xInflection < delta) {
        if (c2 < 0.0 && c1 > 0.0)
            tCurr = 0.0;
        signedDelta = -delta;
    } else {
        // the last of the three places at which the spring is delta from its end
        tCurr = -(2.0 / r) - (c1 / c2);
        signedDelta = delta;
    }

    return newton(
            tCurr, [&](double at) { return (c1 + c2 * at) * std::exp(r * at) + signedDelta; },
            [&](double at) { return (c2 * (r * at + 1.0) + c1 * r) * std::exp(r * at); });
}

// estimateOverDamped (SE:227-301)
double estimateOverDamped(double firstRootReal, double secondRootReal, double p0, double v0,
                          double delta)
{
    const double r1 = firstRootReal;
    const double r2 = secondRootReal;
    const double c2 = (r1 * p0 - v0) / (r1 - r2);
    const double c1 = p0 - c2;

    const double t1 = std::log(std::abs(delta / c1)) / r1;
    const double t2 = std::log(std::abs(delta / c2)) / r2;
    double tCurr = guess(t1, t2);

    const double tInflection = std::log((c1 * r1) / (-c2 * r2)) / (r2 - r1);
    const auto xInflection = [&] {
        return c1 * std::exp(r1 * tInflection) + c2 * std::exp(r2 * tInflection);
    };
    double signedDelta;
    if (std::isnan(tInflection) || tInflection <= 0.0) {
        signedDelta = -delta;
    } else if (tInflection > 0.0 && -xInflection() < delta) {
        if (c2 > 0.0 && c1 < 0.0)
            tCurr = 0.0;
        signedDelta = -delta;
    } else {
        tCurr = std::log(-(c2 * r2 * r2) / (c1 * r1 * r1)) / (r1 - r2);
        signedDelta = delta;
    }

    // a guess that is good enough (SE:281-284)
    if (std::abs(c1 * r1 * std::exp(r1 * tCurr) + c2 * r2 * std::exp(r2 * tCurr)) < 0.0001)
        return tCurr;
    return newton(
            tCurr,
            [&](double at) {
                return c1 * std::exp(r1 * at) + c2 * std::exp(r2 * at) + signedDelta;
            },
            [&](double at) {
                return c1 * r1 * std::exp(r1 * at) + c2 * r2 * std::exp(r2 * at);
            });
}

// Double.toLong() (SE:334): cut towards zero, 0 for what is no number, the ends of the range
// for what lies beyond them
qint64 toLong(double value)
{
    if (std::isnan(value))
        return 0;
    if (value >= double(std::numeric_limits<qint64>::max()))
        return std::numeric_limits<qint64>::max();
    if (value <= double(std::numeric_limits<qint64>::min()))
        return std::numeric_limits<qint64>::min();
    return qint64(value);
}

} // namespace

qint64 FabMenuStagger::durationMillis(const SpringDescription &spring, int from, int to,
                                      int velocity)
{
    // the port's guard, as SpringController has it: what is no spring is over at once
    if (!(spring.mass() > 0.0) || !(spring.stiffness() > 0.0))
        return 0;
    // a spring without damping never rests: MAX_LONG_MILLIS (SE:32, 43-46)
    if (!(spring.damping() > 0.0))
        return std::numeric_limits<qint64>::max() / 1000000;
    // FloatSpringSpec.getDurationNanos (FS:176-187) with the visibility threshold 1 of the
    // menu's spring (FM:213-217): the way and the velocity divided by it, and delta 1
    constexpr double visibilityThreshold = 1.0;
    const double initialDisplacement = double(from - to) / visibilityThreshold;
    const double initialVelocity = double(velocity) / visibilityThreshold;
    constexpr double delta = 1.0;

    // estimateAnimationDurationMillis for a spring given as a constant, a damping coefficient
    // and a mass (SE:91-121), which is what a SpringDescription is; the origin's spring has
    // the mass 1, a stiffness and a damping ratio (SE:59-88), which gives the same roots
    const double criticalDamping = 2.0 * std::sqrt(spring.stiffness() * spring.mass());
    const double dampingRatio = spring.damping() / criticalDamping;
    const double partialRoot =
            spring.damping() * spring.damping() - 4.0 * spring.mass() * spring.stiffness();
    const double divisor = 1.0 / (2.0 * spring.mass());
    const double partialRootReal = partialRoot < 0.0 ? 0.0 : std::sqrt(partialRoot);
    const double partialRootImaginary = partialRoot < 0.0 ? std::sqrt(std::abs(partialRoot)) : 0.0;
    const double firstRootReal = (-spring.damping() + partialRootReal) * divisor;
    const double firstRootImaginary = partialRootImaginary * divisor;
    const double secondRootReal = (-spring.damping() - partialRootReal) * divisor;

    // estimateDurationInternal (SE:305-335)
    if (initialDisplacement == 0.0 && initialVelocity == 0.0)
        return 0;
    const double v0 = initialDisplacement < 0.0 ? -initialVelocity : initialVelocity;
    const double p0 = std::abs(initialDisplacement);
    double seconds;
    if (dampingRatio > 1.0)
        seconds = estimateOverDamped(firstRootReal, secondRootReal, p0, v0, delta);
    else if (dampingRatio < 1.0)
        seconds = estimateUnderDamped(firstRootReal, firstRootImaginary, p0, v0, delta);
    else
        seconds = estimateCriticallyDamped(firstRootReal, p0, v0, delta);
    return toLong(seconds * millisecondsPerSecond);
}

int FabMenuStagger::velocity() const
{
    if (!m_simulation)
        return 0; // AB:354-357
    // Animatable.velocity of an Int (AB:85-86; VC:84-85)
    return int(std::trunc(m_simulation->dx(m_elapsed / millisecondsPerSecond)));
}

void FabMenuStagger::animateTo(int target, const SpringDescription &spring)
{
    if (target == m_target) // FM:256
        return;
    // read before the way before this one is given up (see the header; AB:230)
    const int initialVelocity = velocity();
    m_target = target;
    m_duration = durationMillis(spring, m_value, target, initialVelocity);
    m_elapsed = 0.0;
    // TargetBasedAnimation from the value, a whole number (AB:233-240)
    m_simulation.emplace(spring, double(m_value), double(target), double(initialVelocity));
    // over before it begins (AN:81-83): what is no spring, and a way of 1 at rest
    if (m_duration <= 0)
        setValue(target);
}

void FabMenuStagger::setValue(int value)
{
    m_simulation.reset();
    m_value = value;
    m_target = value;
}

void FabMenuStagger::advance(double milliseconds)
{
    if (!m_simulation)
        return;
    m_elapsed += milliseconds;
    // isFinishedFromNanos (AN:81-83): on the end itself (AN:281-283)
    if (m_elapsed >= double(m_duration)) {
        setValue(m_target);
        return;
    }
    // the place of the spring as a whole number (AN:262-280; VC:84-85)
    const double place = m_simulation->x(m_elapsed / millisecondsPerSecond);
    if (!std::isfinite(place)) {
        setValue(m_target);
        return;
    }
    m_value = int(std::trunc(place));
}

} // namespace Material3
