# SPDX-License-Identifier: BSD-3-Clause
# The motion tokens: the singletons Durations and Easings, the curve type Cubic that C++
# code evaluates, and the framework's curves that C++ code of several parts evaluates
# (curves.h). Not for apps: AnimationController (animationcontroller.h), the source's
# controller on the clock of a control, MotionClock (motionclock.h), the one clock of small
# motions, for the parts toggle, listtile, expansiontile, expansionpanel, stepper and
# datatable, and itemseen.h, whether somebody sees a change that would move.
material3_add_part(
    SOURCES
        durations.h easings.h easings.cpp
        curves.h curves.cpp
        animationcontroller.h animationcontroller.cpp
        motionclock.h motionclock.cpp
        itemseen.h itemseen.cpp
)
