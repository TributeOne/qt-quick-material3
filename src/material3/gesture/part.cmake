# SPDX-License-Identifier: BSD-3-Clause
# What several controls share about the pointer, not for apps: DragFilter (dragfilter.h), a
# press as the source's recognizers see it, for Switch and Slider, which are dragged sideways;
# NoPointer (nopointer.h), the mask of an item that the pointer does not find; PressReplay
# (pressreplay.h), whether a press held back by a swipeable row goes to the window again;
# PointerVelocity and ReleaseVelocity (pointervelocity.h), the velocity at a release as Android's
# VelocityTracker takes it, for the swipeable row and the side sheet; VerticalDrag, the drag up
# and down that moves a sheet, for BottomSheet and DraggableScrollableSheet, with TouchpadPan
# (touchpadpan.h), two fingers on a touchpad as such a drag.
material3_add_part(
    SOURCES dragfilter.h dragfilter.cpp nopointer.h pressreplay.h
        pointervelocity.h pointervelocity.cpp touchpadpan.h touchpadpan.cpp
    QML_FILES VerticalDrag.qml
)
