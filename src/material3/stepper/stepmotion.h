// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its
// AnimatedSize (rendering/animated_size.dart) and the way of a value in its implicitly animated
// widgets (widgets/implicit_animations.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/easings.h"

#include <QtGui/QColor>

namespace Material3 {

// The motions of a Stepper that are not a cross fade, and nothing an app uses. Time comes in by
// advance().

// A color on its way to another one: from what is shown when the end changes, in the whole
// 200 ms again (flutter: widgets/implicit_animations.dart:387-407), along the curve.
class StepColor
{
public:
    static constexpr double duration = 200.0; // kThemeAnimationDuration (theme.dart:20)

    explicit StepColor(const Cubic &curve) : m_curve(curve) { }

    QColor shown() const;
    bool isRunning() const { return m_time < duration; }
    void goTo(const QColor &color);
    // At once
    void show(const QColor &color);
    void advance(double milliseconds);

private:
    Cubic m_curve;
    QColor m_from;
    QColor m_to;
    double m_time = duration;
};

// The height of what the source has in an AnimatedSize with the curve fastOutSlowIn: another
// height of the content is gone to in 200 ms from the height shown, and one that changes again
// in the next frame is followed at once, until it rests (flutter:
// rendering/animated_size.dart:258-377).
class StepHeight
{
public:
    static constexpr double duration = 200.0; // kThemeAnimationDuration (theme.dart:20)

    // The height to show for a content of the given height. Called for every frame of the way
    // and when the content has another height.
    double layOut(double content);
    // The content's height, at once
    void settle(double content);
    // The way's end
    double end() const { return m_to; }
    double shown() const;
    bool isRunning() const { return m_running; }
    void advance(double milliseconds);

private:
    enum State { Stable, Changed, Unstable };

    void restart();

    double m_from = 0.0;
    double m_to = 0.0;
    double m_time = duration;
    State m_state = Stable;
    bool m_running = false;
    // Whether this frame has seen a change already: Qt lays out in several rounds, where the
    // source does it in one, and what they change is one change
    bool m_changedNow = false;
};

} // namespace Material3
