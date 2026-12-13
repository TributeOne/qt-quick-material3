// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its
// AnimationController and CurvedAnimation (animation/animation_controller.dart,
// animation/animations.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

namespace Material3 {

// The source's AnimationController with the direction its CurvedAnimations go by: a value
// from 0 to 1 that runs linearly to one of its ends in the share of the duration that is
// left (flutter: animation/animation_controller.dart:652-669). Time comes in by advance().
struct AnimationController
{
    enum Status { Dismissed, Forward, Reverse, Completed };

    explicit AnimationController(double milliseconds) : duration(milliseconds) { }

    // forward() and reverse()
    void run(bool forward);
    // The value set by hand: the controller comes to rest, between the ends with the status
    // of the direction it had last, as the source's value setter does
    // (flutter: animation/animation_controller.dart, _internalSetValue)
    void setValue(double newValue);
    void advance(double milliseconds);

    // Whether a curve for the way back applies. A CurvedAnimation keeps the curve of the
    // direction it started in until the controller rests at an end
    // (flutter: animation/animations.dart:424-435).
    bool usesReverseCurve() const;

    double duration;
    double value = 0.0;
    Status status = Dismissed;
    bool running = false;

private:
    void setStatus(Status newStatus);

    bool m_forward = true;
    // The status a curve was chosen for, Dismissed while none is kept
    Status m_curve = Dismissed;
    double m_left = 0.0;
};

} // namespace Material3
