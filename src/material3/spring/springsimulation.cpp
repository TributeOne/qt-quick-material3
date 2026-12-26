// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter), see
// springsimulation.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: SS is flutter: physics/spring_simulation.dart.

// No multiplication and addition of this file may become one fused operation, which a
// compiler does on its own where the processor has one (Clang for arm64 by default, also
// without optimization): the source runs on the Dart VM, which rounds after each operation,
// and a fused one rounds once. For most values that is a difference in the last digit. For
// the discriminant it is another solution: the fast effects springs have
// damping² - 4 mass stiffness = 0 in separate operations, a critically damped spring, and
// 4.8e-13 in a fused one, an overdamped spring; the slow effects springs have 4.5e-13 and
// would have 2.4e-13, other roots of the same kind.
//
// What turns it off is the build: the part names this file as NO_FP_CONTRACT_SOURCES
// (part.cmake), which gives GCC and Clang -ffp-contract=off after every other option. The
// pragmas below say the same for a build that does not go through that CMake, and are all
// there is for MSVC. They stand above the first include because GCC's holds only for the
// functions defined after it. They are the weaker means: Clang's does not hold under
// -ffp-contract=fast, and GCC's is an optimization attribute of the functions, not a rule of
// the file. Only Apple's Clang for arm64 was looked at (no fused instruction in the object,
// without optimization and with -O2); GCC and MSVC were not.
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "springsimulation.h"

#include <cmath>

namespace Material3 {

namespace {

// dart:math's e, the base of the powers below: the source writes math.pow(math.e, x) and not
// an exponential function (SS:317)
constexpr double e = 2.718281828459045;

// nearZero() by nearEqual() (flutter: physics/utils.dart:15, 21)
bool nearZero(double a, double epsilon)
{
    return ((a > (0.0 - epsilon)) && (a < (0.0 + epsilon))) || a == 0.0;
}

} // namespace

SpringDescription SpringDescription::withDampingRatio(double mass, double stiffness, double ratio)
{
    return { mass, stiffness, ratio * 2.0 * std::sqrt(mass * stiffness) }; // SS:44
}

double SpringSimulation::discriminant(const SpringDescription &spring)
{
    return spring.damping() * spring.damping() - 4 * spring.mass() * spring.stiffness(); // SS:291
}

SpringSimulation::SpringSimulation(const SpringDescription &spring, double start, double end,
                                   double velocity, bool snapToEnd)
    : m_end(end)
    , m_snapToEnd(snapToEnd)
{
    // the solution is that of the way from the end (SS:227)
    const double distance = start - end;
    const double cmk = discriminant(spring);
    if (cmk > 0.0) { // SS:292
        // _OverdampedSolution (SS:331-338)
        m_type = OverDamped;
        const double r1 = (-spring.damping() - std::sqrt(cmk)) / (2.0 * spring.mass()); // SS:333
        const double r2 = (-spring.damping() + std::sqrt(cmk)) / (2.0 * spring.mass()); // SS:334
        const double c2 = (velocity - r1 * distance) / (r2 - r1); // SS:335
        const double c1 = distance - c2; // SS:336
        m_r = r1;
        m_r2 = r2;
        m_c1 = c1;
        m_c2 = c2;
    } else if (cmk < 0.0) { // SS:293
        // _UnderdampedSolution (SS:363-371)
        m_type = UnderDamped;
        m_w = std::sqrt(4.0 * spring.mass() * spring.stiffness()
                        - spring.damping() * spring.damping())
                / (2.0 * spring.mass()); // SS:364-366
        m_r = -(spring.damping() / 2.0 / spring.mass()); // SS:367
        m_c1 = distance; // SS:368
        m_c2 = (velocity - m_r * distance) / m_w; // SS:369
    } else { // SS:294, also what is not a number
        // _CriticalSolution (SS:304-309)
        m_type = CriticallyDamped;
        m_r = -spring.damping() / (2.0 * spring.mass()); // SS:305
        m_c1 = distance; // SS:306
        m_c2 = velocity - (m_r * distance); // SS:307
    }
}

double SpringSimulation::solutionX(double time) const
{
    switch (m_type) {
    case OverDamped:
        return m_c1 * std::pow(e, m_r * time) + m_c2 * std::pow(e, m_r2 * time); // SS:350
    case UnderDamped:
        return std::pow(e, m_r * time)
                * (m_c1 * std::cos(m_w * time) + m_c2 * std::sin(m_w * time)); // SS:383-384
    case CriticallyDamped:
        break;
    }
    return (m_c1 + m_c2 * time) * std::pow(e, m_r * time); // SS:317
}

double SpringSimulation::solutionDx(double time) const
{
    switch (m_type) {
    case OverDamped:
        return m_c1 * m_r * std::pow(e, m_r * time)
                + m_c2 * m_r2 * std::pow(e, m_r2 * time); // SS:355
    case UnderDamped: {
        const double power = std::pow(e, m_r * time); // SS:389
        const double cosine = std::cos(m_w * time); // SS:390
        const double sine = std::sin(m_w * time); // SS:391
        return power * (m_c2 * m_w * cosine - m_c1 * m_w * sine)
                + m_r * power * (m_c2 * sine + m_c1 * cosine); // SS:392
    }
    case CriticallyDamped:
        break;
    }
    const double power = std::pow(e, m_r * time); // SS:322
    return m_r * (m_c1 + m_c2 * time) * power + m_c2 * power; // SS:323
}

double SpringSimulation::x(double time) const
{
    if (m_snapToEnd && isDone(time)) // SS:242-243
        return m_end;
    return m_end + solutionX(time); // SS:245
}

double SpringSimulation::dx(double time) const
{
    if (m_snapToEnd && isDone(time)) // SS:251-252
        return 0.0;
    return solutionDx(time); // SS:254
}

bool SpringSimulation::isDone(double time) const
{
    // SS:260-261
    return nearZero(solutionX(time), tolerance) && nearZero(solutionDx(time), tolerance);
}

} // namespace Material3
