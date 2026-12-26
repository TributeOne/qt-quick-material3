// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): what its
// AnimationController does with a simulation, animateWith(), velocity, stop() and its tick
// (animation/animation_controller.dart), here with a SpringSimulation.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: AC is flutter: animation/animation_controller.dart.

#pragma once

#include "springsimulation.h"

#include <optional>

namespace Material3 {

// A value that a spring moves, and nothing an app uses: the source's AnimationController
// driven by a SpringSimulation (animateWith(), AC:821-830, 856-866), as a motion object of a
// component owns it. Two things are otherwise than there:
// - it has no bounds. The source's controller keeps its value between lowerBound and
//   upperBound, 0 and 1 unless it is made unbounded (AC:860, 939); a spring that overshoots
//   needs the value beyond its end, so this one is the unbounded controller.
// - animateTo() makes the simulation itself, from where the value is and with the velocity it
//   has, so that an end that changes on the way bends the motion and does not restart it.
//   In the source the caller writes that line: it reads velocity, makes a SpringSimulation
//   from value to the new end and hands it to animateWith(). The velocity has to be read
//   before anything stops the controller, which leaves it without one (AC:408-415), and
//   animateWith() stops it first (AC:827).
//
// Time comes in by advance(), as with AnimationController (animationcontroller.h): the owner
// is a client of the clock of the small motions (motion/motionclock.h), hands on what the
// clock gives it, is running while this is, and calls MotionClock::run() after animateTo().
// A change that nobody sees is not moved to: the owner asks (motion/itemseen.h) and calls
// setValue() then, as the other motion objects do.
//
// Where it rests. A simulation is done when the value is nearer to the end than
// SpringSimulation::tolerance, 0.001, and slower than that in a second, and the value then
// stays where it is, as in the source: near the end and, as a rule, not on it. On the clock
// in steps of 8 ms the fast spatial spring of the expressive scheme rests at 399.9997 on its
// way from 0 to 400, and the default effects spring at 0.000021 on its way from 1 to 0. The
// tolerance is a way, not a share of the way: the same spring is done later over a longer
// way (the first one after 416 ms from 0 to 1 and after 832 ms from 0 to 400), and a value
// that counts in large units is done sooner than its picture is at rest. An owner whose
// value has to rest on the end itself (a whole pixel, an opacity of exactly 0 or 1, what
// `visible: opacity > 0` reads) sets snapToEnd. Both users of a spring in the source do:
// the loading indicator with the flag (loading_indicator.dart:51), the carousel with the
// framework's ScrollSpringSimulation, whose place is the end once it is done
// (carousel.dart:1574; flutter: physics/spring_simulation.dart:271-281).
//
// The port's guard, not the source's. The source asserts nothing about a spring, and a
// simulation of what is none (no mass or no stiffness, as a default-constructed
// SpringDescription has, a negative one, numbers that overflow) or from a place that is no
// number gives no numbers: it would never be done, and the clock of the owner would never
// stop. Here such a motion is over at once: the value is the end, there is no velocity, and
// it is not running. animateTo() does that for a description that is no spring and when the
// place or the velocity of the new simulation is not finite at its start, advance() when
// either is not finite later.
class SpringController
{
public:
    explicit SpringController(const SpringDescription &spring, double value = 0.0)
        : spring(spring)
        , m_value(value)
    {
    }

    // The spring of the next animateTo(); one that is on its way keeps the spring it has
    SpringDescription spring;
    // snapToEnd of the simulations it makes (flutter: physics/spring_simulation.dart:224):
    // the value is the end itself once the simulation is done, where it is otherwise only
    // nearer to it than the tolerance (see "Where it rests" above). It does not change when
    // the simulation is done.
    bool snapToEnd = false;

    double value() const { return m_value; }
    // In units a second; 0 while it is not running (AC:408-415)
    double velocity() const;
    bool isRunning() const { return m_simulation.has_value(); }
    // Where it goes, or where it was put last
    double target() const { return m_target; }

    // On its way to the end from now on, also when it is there already: the first advance()
    // finds that out, as the source's first tick does (AC:940-945)
    void animateTo(double target);
    // The same with a velocity of its own, in units a second, in the place of the one it has:
    // what a drag hands over when it lets go, as a caller of the source does that makes the
    // SpringSimulation with the velocity of the release (carousel.dart:1574; AC:821-830)
    void animateTo(double target, double velocity);
    // It stays where it is (AC:886-895)
    void stop();
    // There at once, and at rest
    void setValue(double value);
    // The time that passed, in milliseconds, never negative (the clock hands out none that
    // is); without effect while it is not running, and 0 changes nothing
    void advance(double milliseconds);

private:
    // The guard: on the end, at rest
    void finishAtTarget();

    double m_value;
    double m_target = m_value;
    // While it is running, with the time since its start (AC:858-859)
    std::optional<SpringSimulation> m_simulation;
    double m_elapsed = 0.0;
};

} // namespace Material3
