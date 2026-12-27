// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the animation
// by which its FloatingActionButtonMenu shows its items one after the other
// (commonMain/androidx/compose/material3/FloatingActionButtonMenu.kt), and from Compose
// Animation Core 1.12.0
// (https://developer.android.com/jetpack/androidx/releases/compose-animation): what an
// animation of whole numbers by a spring with a visibility threshold is there, the
// estimate of a spring's duration (commonMain/androidx/compose/animation/core/
// SpringEstimation.kt), the end of an animation at its duration (Animation.kt,
// FloatAnimationSpec.kt), the whole numbers (VectorConverters.kt) and where a new end begins
// (Animatable.kt). Copyright 2024 The Android Open Source Project. Copyright 2020 The Android
// Open Source Project. Copyright 2019 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: FM is compose material3: FloatingActionButtonMenu.kt; of compose
// animation core 1.12.0: SE is SpringEstimation.kt, AN Animation.kt, FS FloatAnimationSpec.kt,
// VC VectorConverters.kt, AB Animatable.kt.

#pragma once

#include "spring/springsimulation.h"

#include <QtCore/qtypes.h>

#include <optional>

namespace Material3 {

// How many items of a FloatingActionButtonMenu the stagger shows at a moment, and nothing an
// app uses: the origin's Animatable<Int> that goes to the number of items when the menu
// expands and to 0 when it collapses (FM:205, 253-261), by the slow effects spring of the
// motion scheme with the visibility threshold 1 (FM:208-218). The item with the index i of
// count items is shown while i >= count - value() (FM:283).
//
// Three things make it what it is, and each is the origin's arithmetic, not its rounding of
// a picture, so each is kept:
// - the number is whole, the spring's place cut towards zero (VC:84-85). On its way up from
//   0 it is 1 when the spring has passed 1, and on its way down from 4 it is 3 with the
//   first step.
// - the way is over at its estimated duration, and the number is then the end itself
//   (AN:81-83, 262-283). With the threshold 1 that is the whole millisecond at which the
//   spring is last 1 from its end (FS:176-187; SE:36-88, 305-335): where the cut number
//   would turn to the one before the last. So the last two items come together, and none
//   waits for the tail of the spring, which is what the origin sets the threshold for
//   (FM:210-217).
// - a new end on the way begins at the whole number that is shown, with the velocity cut to
//   a whole number of items a second (AB:230, 233-240): the animation knows no fraction. The
//   velocity is kept and not 0. That rests on reasoning about the order in which the origin
//   cancels: animateTo() is called in a coroutine of the menu's scope that nothing cancels
//   (FM:257-259), and it reads the velocity as its default argument (AB:230) before it takes
//   the mutex that stops the animation before it, which then has none left (AB:301,
//   324-326, 354-357).
//
// Time comes in by advance(), in milliseconds, from the clock of the layout that owns it
// (fabmenulayout.h). The origin counts a spring's time in whole milliseconds too (FS:152).
class FabMenuStagger
{
public:
    // estimateAnimationDurationMillis() of a spring on a way of whole numbers with the
    // threshold 1 (FS:176-187; SE:36-88, 305-335): the milliseconds, cut, after which the
    // spring stays nearer than 1 to its end; of an underdamped one, at which the envelope of
    // its swing is 1 (SE:128-141). 0 where there is no way (SE:314-316); the origin's
    // longest time, which never comes, for a spring without damping (SE:32, 43-46); and 0
    // for what has no mass or no stiffness, which the origin's spring cannot be.
    static qint64 durationMillis(const SpringDescription &spring, int from, int to, int velocity);

    int value() const { return m_value; }
    // Where it goes, or where it was put last
    int target() const { return m_target; }
    bool isRunning() const { return m_simulation.has_value(); }
    // In items a second, cut towards zero; 0 while it rests (AB:354-357)
    int velocity() const;

    // On its way to another end from the number that is shown (see above); nothing where it
    // goes there already (FM:256)
    void animateTo(int target, const SpringDescription &spring);
    // There at once, and at rest
    void setValue(int value);
    // The time that passed, in milliseconds
    void advance(double milliseconds);

private:
    int m_value = 0;
    int m_target = 0;
    std::optional<SpringSimulation> m_simulation;
    double m_elapsed = 0.0;
    qint64 m_duration = 0;
};

} // namespace Material3
