# SPDX-License-Identifier: BSD-3-Clause
# What several controls share about the pointer, not for apps: DragFilter (dragfilter.h), a
# press as the source's recognizers see it, for Switch and Slider, which are dragged sideways;
# NoPointer (nopointer.h), the mask of an item that the pointer does not find; PressReplay
# (pressreplay.h), whether a press held back by a swipeable row goes to the window again;
# PointerVelocity and ReleaseVelocity (pointervelocity.h), the velocity at a release as Android's
# VelocityTracker takes it, for the swipeable row and the side sheet, and ComposeVelocity
# (composevelocity.h), the same as Jetpack Compose's own tracker takes it, for what a component
# of Material 3 Expressive hands a spring; ScrollFling (scrollfling.h), the velocity with which the
# source lets a scroll view go, for one that rests on pages, and FingerWay with isDragOf()
# (fingerway.h), whose drag a slanting finger is there; LateDrag (latedrag.h), a finger that is
# lifted before its drag has reached the Flickable; DraggedPlace (draggedplace.h), the place
# of pages that move under a resting finger, from which its drag goes on; VerticalDrag, the drag up
# and down that moves a sheet, for BottomSheet and DraggableScrollableSheet, with TouchpadPan
# (touchpadpan.h), two fingers on a touchpad as such a drag.
material3_add_part(
    SOURCES dragfilter.h dragfilter.cpp nopointer.h pressreplay.h
        pointervelocity.h pointervelocity.cpp touchpadpan.h touchpadpan.cpp
        composevelocity.h composevelocity.cpp scrollfling.h scrollfling.cpp
        fingerway.h fingerway.cpp latedrag.h latedrag.cpp draggedplace.h draggedplace.cpp
    QML_FILES VerticalDrag.qml
    # the fit rounds as Compose's does, in single precision (composevelocity.cpp)
    NO_FP_CONTRACT_SOURCES composevelocity.cpp
)
