// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its
// SpringDescription, SpringType and SpringSimulation with the three solutions of a spring
// (physics/spring_simulation.dart), the default of its Tolerance (physics/tolerance.dart) and
// its nearZero (physics/utils.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: SS is flutter: physics/spring_simulation.dart.

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The constants of a spring: the source's SpringDescription (SS:23-159). A value. In QML it
// is what the singleton Springs gives, read-only:
//
//     Springs.expressiveFastSpatial.stiffness
//
// C++ code makes one of its three numbers and gives it to a SpringSimulation.
class SpringDescription
{
    Q_GADGET
    Q_PROPERTY(double mass READ mass FINAL)
    Q_PROPERTY(double stiffness READ stiffness FINAL)
    Q_PROPERTY(double damping READ damping FINAL)
    QML_VALUE_TYPE(springDescription)

public:
    // No spring: what QML has before a value is assigned. Not for a simulation, whose
    // solutions divide by the mass.
    constexpr SpringDescription() = default;
    // The mass, the stiffness and the damping coefficient (SS:27)
    constexpr SpringDescription(double mass, double stiffness, double damping)
        : m_mass(mass)
        , m_stiffness(stiffness)
        , m_damping(damping)
    {
    }

    // The spring of a mass, a stiffness and a damping ratio: 1 is a critically damped spring,
    // above it an overdamped one, below it an underdamped one (SS:40-44). In doubles the
    // ratio 1 need not give the critical solution, see SpringSimulation::type().
    static SpringDescription withDampingRatio(double mass, double stiffness, double ratio = 1.0);

    // In the unit system of the framework's simulations, where a way is in logical pixels (or
    // whatever the simulated value counts) and a time in seconds: the mass in a unit M
    // (SS:84-91), the stiffness in M/s² (SS:93-102), the damping coefficient, not the ratio,
    // in M/s (SS:104-117).
    constexpr double mass() const { return m_mass; }
    constexpr double stiffness() const { return m_stiffness; }
    constexpr double damping() const { return m_damping; }

    friend constexpr bool operator==(const SpringDescription &a, const SpringDescription &b)
    {
        return a.m_mass == b.m_mass && a.m_stiffness == b.m_stiffness
                && a.m_damping == b.m_damping;
    }
    friend constexpr bool operator!=(const SpringDescription &a, const SpringDescription &b)
    {
        return !(a == b);
    }

private:
    double m_mass = 0.0;
    double m_stiffness = 0.0;
    double m_damping = 0.0;
};

// Where a spring is at a time: the source's SpringSimulation (SS:204-267), a function of the
// seconds since its start, with nothing that changes. It goes from a start to an end with a
// velocity at the start, in units of the way a second.
//
// Every expression is the source's, in doubles and in its order, so that a value here is the
// original's to the last digits (tests/auto/spring/tst_springsimulation.cpp says how near).
class SpringSimulation
{
public:
    // The enumerators of SpringType (SS:164-175), which of the three solutions the spring has
    enum Type {
        CriticallyDamped,
        UnderDamped,
        OverDamped,
    };

    // How near to the end, and how slow in units a second, is done: the default of the
    // source's Tolerance for both (flutter: physics/tolerance.dart:14-20)
    static constexpr double tolerance = 1e-3;

    // snapToEnd: x() is the end itself and dx() is 0 once the simulation is done (SS:219-228)
    SpringSimulation(const SpringDescription &spring, double start, double end, double velocity,
                     bool snapToEnd = false);

    // The number whose sign chooses the solution, damping² - 4 mass stiffness, as the source
    // computes it in doubles (SS:291): above 0 overdamped, below 0 underdamped, 0 itself
    // critical. Rounding decides for a spring whose exact number is 0.
    static double discriminant(const SpringDescription &spring);

    Type type() const { return m_type; }
    double end() const { return m_end; }

    // The place and the velocity, time in seconds since the start (SS:240-256)
    double x(double time) const;
    double dx(double time) const;
    // Whether the place and the velocity are both nearer to the end and to 0 than the
    // tolerance, and neither is at it (SS:258-262)
    bool isDone(double time) const;

private:
    // The solution, a way from the end: _SpringSolution (SS:285-397)
    double solutionX(double time) const;
    double solutionDx(double time) const;

    double m_end;
    bool m_snapToEnd;
    Type m_type;
    // The numbers of the solution, named as in the source: critical _r, _c1, _c2 (SS:313),
    // overdamped _r1, _r2, _c1, _c2 (SS:346), underdamped _w, _r, _c1, _c2 (SS:379)
    double m_r = 0.0; // critical and underdamped: _r; overdamped: _r1
    double m_r2 = 0.0; // overdamped only
    double m_w = 0.0; // underdamped only
    double m_c1 = 0.0;
    double m_c2 = 0.0;
};

} // namespace Material3
