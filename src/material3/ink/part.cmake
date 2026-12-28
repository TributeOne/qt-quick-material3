# SPDX-License-Identifier: BSD-3-Clause
# The ink: the type StateLayer, which a control puts over its container to show that it is
# hovered, focused or pressed, with the ripple. inkripple.h is the source's ripple and its
# highlights as functions of time, InkFeatures (the inside of StateLayer, not for apps) is
# what a state layer shows at a moment, and statelayer.frag draws it. HoverSensor is the
# hover of a mouse, never of a finger, that controls give to their state layer; it asks
# PointerWatch (not for apps), which tells the two apart. InkOnNeed makes the ink of a control,
# a ControlInk, with the first hover, focus or press (not for apps); moduleitem_p.h makes an
# item of the module for it. TapDown (not for apps) is the press as the ink of a control shows
# it, late where a finger's press may still become a drag.
material3_add_part(
    SOURCES
        inkripple.h inkripple.cpp inkfeatures.h inkfeatures.cpp
        pointerwatch.h pointerwatch.cpp
        inkonneed.h inkonneed.cpp moduleitem_p.h moduleitem.cpp
    QML_FILES StateLayer.qml HoverSensor.qml ControlInk.qml TapDown.qml
    SHADERS statelayer.frag
)
