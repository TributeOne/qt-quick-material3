// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the velocity
// trackers of its scroll views (gestures/velocity_tracker.dart) and which end of a drag is a fling
// for them (gestures/monodrag.dart, widgets/scroll_physics.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: GT gestures/velocity_tracker.dart, MD gestures/monodrag.dart, SP
// widgets/scroll_physics.dart, SC widgets/scroll_configuration.dart, SW widgets/scrollable.dart.

#pragma once

#include <QtCore/QList>

namespace Material3 {

// The velocity along one axis with which a finger lets a scroll view of the source go, by the
// platform. A drag that is no scroll view's has another (pointervelocity.h,
// ReleaseVelocity.Flutter).
//
// The tracker (SC:213-229) is fed every event of the press from the press on (MD:656-667):
// - Android, and Windows and Linux: VelocityTracker.withKind, the slope at the newest sample of the
//   polynomial of degree 2 that fits the samples best (GT:189-255). Those are the ones from the
//   newest back while each is no older than 100 ms than it and no more than 40 ms from the one
//   after it, and at least three. The source solves the fit by a QR decomposition
//   (gestures/lsq_solver.dart), this by its closed form, whose sums over whole milliseconds are
//   exact: the two are the same to nine digits. Without a solution, the times being fewer than
//   three different ones, there is no velocity in either.
// - iOS: the ways between the last four samples over their times, weighted 0.6, 0.35 and 0.05
//   from the oldest to the newest (GT:366-369). A way that is missing, since there are fewer
//   samples, is 0, and so is one in no time (GT:328-347).
// - MacOS: the same with 0.15, 0.65 and 0.2 (GT:436-439).
//
// It counts as a fling only if it is faster than the least velocity and the way of its samples is
// longer than 18 (MD:1007-1011); otherwise there is none. The way is that of the samples of the
// fit (GT:232-255), on iOS and macOS that of the last 20 whatever their times are (GT:371-396).
// The 18 are those of every device, a mouse too: a scroll view gives the recognizer its physics'
// minFlingDistance (SW:800, 824; SP:457), and so its hit slop, 1 with a mouse, is not asked.
//
// Two clocks: the samples have the times of their events, and whether the finger has rested before
// the lift is told by the program's own clock (GT:152-168, 181, 350, 423), which the caller has.
class ScrollFling
{
public:
    enum Platform { Android, IOS, MacOS };

    explicit ScrollFling(Platform platform = Android) : m_platform(platform) { }

    void press(qint64 milliseconds, double position);
    void move(qint64 milliseconds, double position);
    // Takes the last sample back
    void withdraw();
    // The velocity in positions a second at a lift, so long after the last sample on the
    // program's clock; 0 without a fling
    double release(qint64 sinceLastSample) const;

    // kMinFlingVelocity (gestures/constants.dart:90), twice that with BouncingScrollPhysics
    // (SP:780), which iOS and macOS have (SC:243-256)
    static constexpr double leastVelocity(Platform platform)
    {
        return platform == Android ? 50.0 : 100.0;
    }
    // kMaxFlingVelocity (gestures/constants.dart:95), 8 times that with
    // ScrollDecelerationRate.fast (SP:807-810), which macOS has
    static constexpr double mostVelocity(Platform platform)
    {
        return platform == MacOS ? 64000.0 : 8000.0;
    }
    // minFlingDistance: kTouchSlop (SP:457, gestures/constants.dart:65)
    static constexpr double leastWay = 18.0;
    // _assumePointerMoveStoppedMilliseconds, _historySize and _sampleSize, _horizonMilliseconds,
    // _minSampleSize (GT:142-145, 303)
    static constexpr qint64 stoppedTime = 40;
    static constexpr int historySize = 20;
    static constexpr qint64 horizon = 100;
    static constexpr int minSampleSize = 3;

private:
    struct Sample
    {
        qint64 time;
        double position;
    };
    struct Estimate
    {
        double velocity;
        // from the oldest sample that counts to the newest (VelocityEstimate.offset)
        double way;
    };
    Estimate fit() const;
    double velocityBefore(qsizetype fromLast) const;

    Platform m_platform;
    // the newest last
    QList<Sample> m_samples;
};

} // namespace Material3
