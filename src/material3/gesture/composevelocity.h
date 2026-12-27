// SPDX-License-Identifier: BSD-3-Clause
// Derived from Compose UI 1.12.0
// (https://developer.android.com/jetpack/androidx/releases/compose-ui): its velocity tracker
// for a pointer's position, the strategy Lsq2
// (commonMain/androidx/compose/ui/input/pointer/util/VelocityTracker.kt,
// PlatformVelocityTracker.kt).
// Copyright 2019 The Android Open Source Project (VelocityTracker.kt)
// Copyright 2025 The Android Open Source Project (PlatformVelocityTracker.kt)
// Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration
// and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: VT compose ui 1.12.0: input/pointer/util/VelocityTracker.kt, PV the same
// library's input/pointer/util/PlatformVelocityTracker.kt.

#pragma once

#include <QtCore/QList>
#include <QtCore/qtypes.h>

namespace Material3 {

// The velocity of a drag at its release as Jetpack Compose takes it, and nothing an app uses:
// the tracker its drags feed and ask at the lift (with what, and from when on, see
// ReleaseVelocity, pointervelocity.h, which feeds this one), which is its own
// (Lsq2VelocityTracker, PV:66-122, with VelocityTracker1D, VT:141-338) unless an app turns on
// Android's (isFrameworkVelocityTrackerEnabled, off by default). What a component of Material 3
// Expressive hands a spring when a drag lets go comes from here, since which spring takes a
// component, and with what velocity, is Compose's (docs/decisions/0032).
//
// It is not Android's tracker (PointerVelocity, pointervelocity.h), though both fit a
// polynomial of degree 2 to the last 100 ms:
// - fewer than three samples give no velocity (VT:179-183, 274), where Android's takes the
//   slope of two;
// - two samples at one time both count (VT:226-229), where Android's keeps the later one;
// - it computes in single precision, by the QR decomposition of its polyFitLeastSquares
//   (VT:383-475), and so does this, operation by operation: for the same samples the
//   velocity is the float Compose has, also where the fit is poor. The samples are not the
//   same on a device: Compose fits physical pixels at the times of Android's events, and is
//   fed the samples the system batched between two events too (PV:102-105), which Qt does
//   not hand on.
// The rest is the same idea:
// - a press forgets what came before and is the first sample (PV:90-92, 101-106); a move adds
//   one (VT:226-229). The last 20 are kept (HistorySize, VT:31).
// - at the lift, which adds no sample (PV:101), the samples count from the newest back while
//   each is no older than 100 ms than the newest (HorizonMilliseconds, VT:34) and no more than
//   40 ms from the one after it (AssumePointerMoveStoppedMilliseconds, VT:30; VT:251-272).
// - a lift more than 40 ms after the last event has no velocity (PV:110-114), nor has a fit
//   that gives no number (VT:309-310).
// Flutter's own tracker, of the drags of its Material library (flutter 3.47.9:
// gestures/velocity_tracker.dart:140-262 with gestures/lsq_solver.dart), is the same fit over
// the same samples: the last 20, 100 ms, 40 ms, at least three, by the same QR decomposition.
// It computes in doubles, and a fit without a solution gives no velocity there. For the series
// of the tests this estimator gives its numbers to five digits (800.000 there, 799.991 here);
// the Material 3 level of a component uses it so, fed as the source's drag feeds its tracker
// (pointervelocity.h, ReleaseVelocity.Flutter).
//
// Positions are logical pixels at times in whole milliseconds of the events, the velocity is
// in logical pixels a second. It is not clamped here: who asks clamps to the fastest fling, as
// Compose's drag does (VT:303-315 with the maximumFlingVelocity it is given).
class ComposeVelocity
{
public:
    void press(qint64 milliseconds, double position);
    void move(qint64 milliseconds, double position);
    // The velocity at a lift at the time, in positions a second; 0 without one
    double release(qint64 milliseconds) const;
    // How far the pointer went within the samples that count for that velocity, from the
    // oldest of them to the newest; 0 for a pointer that stopped before the lift. The
    // source's drag takes no velocity from a way that is too short (pointervelocity.h,
    // ReleaseVelocity.Flutter).
    double releaseOffset(qint64 milliseconds) const;

    // AssumePointerMoveStoppedMilliseconds, HistorySize, HorizonMilliseconds (VT:30, 31, 34)
    // and the least number of samples of Lsq2 (VT:182)
    static constexpr qint64 stoppedTime = 40;
    static constexpr int historySize = 20;
    static constexpr qint64 horizon = 100;
    static constexpr int minSampleSize = 3;

private:
    struct Sample
    {
        qint64 time;
        float position;
    };

    // The samples that count at a lift, from the newest back, as arrays of the fit; their
    // number
    template <typename Rows>
    int collect(qint64 milliseconds, Rows &positions, Rows &times) const;

    // the newest last
    QList<Sample> m_samples;
    // the time of the last event (lastMoveEventTimeStamp, PV:115)
    qint64 m_last = 0;
};

} // namespace Material3
