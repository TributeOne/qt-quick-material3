// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): how a shape
// of four corner sizes goes from one to the next (commonMain/androidx/compose/material3/
// internal/AnimatedShape.kt), and from Compose Foundation 1.12.0: the corner sizes of such a
// shape, what lies between two of them and how its corners fit into a box
// (commonMain/androidx/compose/foundation/shape/CornerSize.kt, RoundedCornerShape.kt,
// CornerBasedShape.kt), and from Compose Animation Core 1.12.0: what is left of the velocity
// of a way that is cancelled (commonMain/androidx/compose/animation/core/Animatable.kt).
// Copyright 2024 The Android Open Source Project. Copyright 2020 The Android Open Source
// Project. Copyright 2019 The Android Open Source Project. Used under the Apache License,
// Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of
// this project (BSD-3-Clause, see LICENSE).
//
// Short references: AS is compose material3: internal/AnimatedShape.kt, CS compose foundation
// 1.12.0: shape/CornerSize.kt, RC compose foundation 1.12.0: shape/RoundedCornerShape.kt, CB
// compose foundation 1.12.0: shape/CornerBasedShape.kt, AN compose animation core 1.12.0:
// Animatable.kt.

#pragma once

#include "spring/springcontroller.h"

#include <array>

namespace Material3 {

// The size of a corner: so many pixels (CS:49-50) and so much of the shorter side of the box
// (CS:90-99), added. One of the origin's corner sizes is either; what lies between two of
// them is the mean of what each is in the box (RC:142-148), which is such a sum again.
struct CornerSize
{
    double pixels = 0.0;
    // the share of the shorter side: 0.5 is the origin's 50 percent, a full corner
    double share = 0.0;

    static constexpr CornerSize dp(double pixels) { return { pixels, 0.0 }; }
    // ShapeDefaults.CornerFull, CircleShape: 50 percent (compose material3: tokens/
    // ShapeTokens.kt:46; RC:150-151)
    static constexpr CornerSize full() { return { 0.0, 0.5 }; }

    // toPx (CS:39)
    constexpr double in(double shortestSide) const { return pixels + share * shortestSide; }
    // lerp (RC:142-148)
    static constexpr CornerSize lerp(const CornerSize &a, const CornerSize &b, double t)
    {
        return { a.pixels + (b.pixels - a.pixels) * t, a.share + (b.share - a.share) * t };
    }

    friend constexpr bool operator==(const CornerSize &a, const CornerSize &b)
    {
        return a.pixels == b.pixels && a.share == b.share;
    }
};

// A rounded rectangle by its four corners, the origin's RoundedCornerShape, named as there:
// the start is the left edge, and the right one in a mirrored layout
struct CornerShape
{
    CornerSize topStart;
    CornerSize topEnd;
    CornerSize bottomEnd;
    CornerSize bottomStart;

    static constexpr CornerShape all(const CornerSize &size) { return { size, size, size, size }; }

    // lerp (RC:133-140)
    static constexpr CornerShape lerp(const CornerShape &a, const CornerShape &b, double t)
    {
        return { CornerSize::lerp(a.topStart, b.topStart, t),
                 CornerSize::lerp(a.topEnd, b.topEnd, t),
                 CornerSize::lerp(a.bottomEnd, b.bottomEnd, t),
                 CornerSize::lerp(a.bottomStart, b.bottomStart, t) };
    }

    // The radii the shape is drawn with in a box, top start, top end, bottom end, bottom start:
    // the two corners of an edge that are together longer than the shorter side are made
    // smaller by one factor (CB:52-62). The origin stops at a negative corner (CB:63-69); here
    // such a corner, which only a spring far beyond its end could give, is none.
    std::array<double, 4> radiiIn(double width, double height) const;

    friend constexpr bool operator==(const CornerShape &a, const CornerShape &b)
    {
        return a.topStart == b.topStart && a.topEnd == b.topEnd && a.bottomEnd == b.bottomEnd
                && a.bottomStart == b.bottomStart;
    }
};

// A shape of four corners on its way from one to the next, and nothing an app uses: the
// origin's AnimatedShapeState (AS:47-122), by which its toggle buttons, and so the buttons of
// its connected button group and of its split button, change their shape when they are pressed
// and when they are checked. Who owns one gives it the time of its clock (advance()) and draws
// shown() after each step.
//
// - One number goes from 0 to 1 by a spring, the progress (AS:53), and what is shown is what
//   lies between the shape the way began with and the shape it goes to, at that progress
//   (AS:66-79). A spring that goes beyond 1 shows a shape beyond the end.
// - Back to the shape the way began with, the way turns round: the two shapes change places
//   and the progress is what was left of it (AS:84-95), from rest. The origin's code means
//   to keep the velocity, turned: it reads the velocity of the progress and hands it to the
//   new way (AS:91-95). The running original has none to hand on. The way to the other
//   shape runs in an effect that is cancelled before the effect of the new shape begins
//   (AS:180), and a number whose way is cancelled is left without a velocity (AN:324-326,
//   354-357), so what is read is 0. The comparison with the running original shows it
//   (tools/compose_reference, the scene connected_release_mid_press: let go on its way, a
//   corner goes back from the first picture on and never on towards the pressed shape), and
//   it decides (docs/decisions/0033). What is shown is so the same as on a way that begins
//   anew from what is shown; the two differ only in which shape counts as the one the way
//   began with, for the turn after it.
// - To any other shape the way begins anew from what is shown at that moment, at rest
//   (AS:96-120): the progress is put to 0, which leaves it without a velocity.
// - The same shape again changes nothing (AS:82).
// - The progress rests on 1 itself, as the origin's animation ends on its target.
class CornerShapeMotion
{
public:
    explicit CornerShapeMotion(const CornerShape &shape);

    // On its way to a shape by a spring, from what is shown
    void animateTo(const CornerShape &shape, const SpringDescription &spring);
    // That shape at once, and at rest
    void jumpTo(const CornerShape &shape);

    // Where it goes
    const CornerShape &target() const { return m_target; }
    CornerShape shown() const;
    double progress() const { return m_progress.value(); }
    bool isRunning() const { return m_progress.isRunning(); }
    void advance(double milliseconds) { m_progress.advance(milliseconds); }

private:
    CornerShape m_start;
    CornerShape m_target;
    SpringController m_progress;
};

} // namespace Material3
