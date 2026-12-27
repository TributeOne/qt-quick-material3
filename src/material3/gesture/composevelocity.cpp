// SPDX-License-Identifier: BSD-3-Clause
// Derived from Compose UI 1.12.0, see composevelocity.h.
// Copyright 2019 The Android Open Source Project. Copyright 2025 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references as in composevelocity.h.

// No multiplication and addition of this file may become one fused operation: the fit is
// Compose's in single precision, operation by operation, and the JVM rounds after each. The
// part names this file as NO_FP_CONTRACT_SOURCES (part.cmake); the pragmas say the same for
// another build, see spring/springsimulation.cpp.
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "composevelocity.h"

#include <array>
#include <cmath>

namespace Material3 {

namespace {

using Row = std::array<float, ComposeVelocity::historySize>;

// FloatArray.dot (VT:580-586) over the first count entries, which is all a row has here
float dot(const Row &a, const Row &b, int count)
{
    float result = 0.0f;
    for (int i = 0; i < count; ++i)
        result += a[i] * b[i];
    return result;
}

// polyFitLeastSquares (VT:383-475) for the degree 2 and at least three samples, which is how
// the tracker calls it (VT:329-338): the coefficient of x, the slope at x = 0
float slopeOfQuadraticFit(const Row &x, const Row &y, int m)
{
    static constexpr int n = 3;
    // The x vector as a matrix A (VT:412-418)
    std::array<Row, n> a {};
    for (int h = 0; h < m; ++h) {
        a[0][h] = 1.0f;
        for (int i = 1; i < n; ++i)
            a[i][h] = a[i - 1][h] * x[h];
    }
    // Gram-Schmidt: the orthonormal basis Q and the upper triangular R (VT:420-446)
    std::array<Row, n> q {};
    std::array<std::array<float, n>, n> r {};
    for (int j = 0; j < n; ++j) {
        Row &w = q[j];
        w = a[j];
        for (int i = 0; i < j; ++i) {
            const Row &z = q[i];
            const float product = dot(w, z, m);
            for (int h = 0; h < m; ++h)
                w[h] -= product * z[h];
        }
        // fastCoerceAtLeast(1e-6f) of the norm (VT:438)
        const float norm = std::sqrt(dot(w, w, m));
        const float inverseNorm = 1.0f / (norm < 1e-6f ? 1e-6f : norm);
        for (int h = 0; h < m; ++h)
            w[h] *= inverseNorm;
        for (int i = 0; i < n; ++i)
            r[j][i] = i < j ? 0.0f : dot(w, a[i], m);
    }
    // R B = Qt Y from the last coefficient up (VT:448-473)
    std::array<float, n> coefficients {};
    for (int i = n - 1; i >= 0; --i) {
        float c = dot(q[i], y, m);
        for (int j = n - 1; j > i; --j)
            c -= r[i][j] * coefficients[j];
        coefficients[i] = c / r[i][i];
    }
    return coefficients[1];
}

} // namespace

void ComposeVelocity::press(qint64 milliseconds, double position)
{
    // resetTracking() at a press (PV:90-92, 118-122), then its place (PV:101-106)
    m_samples.clear();
    move(milliseconds, position);
}

void ComposeVelocity::move(qint64 milliseconds, double position)
{
    // addDataPoint (VT:226-229): a ring of HistorySize
    m_samples.append({ milliseconds, float(position) });
    if (m_samples.size() > historySize)
        m_samples.removeFirst();
    m_last = milliseconds; // PV:115
}

template <typename Rows>
int ComposeVelocity::collect(qint64 milliseconds, Rows &positions, Rows &times) const
{
    // the pointer stopped before it was lifted (PV:110-114)
    if (m_samples.isEmpty() || milliseconds - m_last > stoppedTime)
        return 0;
    // calculateVelocity (VT:239-283): from the newest back while the motion is one
    int count = 0;
    const Sample &newest = m_samples.constLast();
    const Sample *previous = &newest;
    for (qsizetype i = m_samples.size() - 1; i >= 0 && count < historySize; --i) {
        const Sample &sample = m_samples.at(i);
        const float age = float(newest.time - sample.time);
        const float delta = float(std::abs(sample.time - previous->time));
        previous = &sample;
        if (age > float(horizon) || delta > float(stoppedTime))
            break;
        positions[count] = sample.position;
        times[count] = -age;
        ++count;
    }
    return count;
}

double ComposeVelocity::release(qint64 milliseconds) const
{
    Row positions {};
    Row times {};
    const int count = collect(milliseconds, positions, times);
    if (count < minSampleSize)
        return 0.0;
    // a position a millisecond, times 1000 (VT:274-283)
    const float velocity = slopeOfQuadraticFit(times, positions, count) * 1000.0f;
    // VT:309-310
    if (std::isnan(velocity))
        return 0.0;
    return double(velocity);
}

// VelocityEstimate.offset of the source's tracker (flutter 3.47.9:
// gestures/velocity_tracker.dart:232, 244): the newest sample less the oldest that counts
double ComposeVelocity::releaseOffset(qint64 milliseconds) const
{
    Row positions {};
    Row times {};
    const int count = collect(milliseconds, positions, times);
    if (count == 0)
        return 0.0;
    return double(positions[0]) - double(positions[count - 1]);
}

} // namespace Material3
