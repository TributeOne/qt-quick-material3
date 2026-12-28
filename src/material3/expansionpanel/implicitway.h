// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): its
// ImplicitlyAnimatedWidgetState (widgets/implicit_animations.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "motion/animationcontroller.h"
#include "motion/easings.h"

namespace Material3 {

// The way of a value that goes from where it is to a new end, always in the whole duration: how
// the source's AnimatedContainer and AnimatedSize move (flutter:
// widgets/implicit_animations.dart:387-407, rendering/animated_size.dart). Who owns it keeps
// the two ends. The curve is fastOutSlowIn, the one that an ExpansionPanelList has everywhere.
class ImplicitWay
{
public:
    ImplicitWay() { finish(); }

    void begin(double duration)
    {
        m_controller.duration = duration;
        m_controller.setValue(0.0);
        m_controller.run(true);
        if (!m_controller.running)
            finish();
    }
    void finish() { m_controller.setValue(1.0); }
    void advance(double milliseconds) { m_controller.advance(milliseconds); }
    bool isRunning() const { return m_controller.running; }
    // Curves.fastOutSlowIn (flutter: animation/curves.dart:1867)
    double share() const { return Easings::legacy.transform(m_controller.value); }

private:
    AnimationController m_controller { 0.0 };
};

} // namespace Material3
