# SPDX-License-Identifier: BSD-3-Clause
# The motion tokens: the singletons Durations and Easings, and the curve type Cubic that
# C++ code evaluates. Not for apps: AnimationController (animationcontroller.h), the source's
# controller on the clock of a control.
material3_add_part(
    SOURCES
        durations.h easings.h easings.cpp
        animationcontroller.h animationcontroller.cpp
)
