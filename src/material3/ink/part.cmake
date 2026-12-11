# SPDX-License-Identifier: BSD-3-Clause
# The ink: the type StateLayer, which a control puts over its container to show that it is
# hovered, focused or pressed, with the ripple. inkripple.h is the source's ripple and its
# highlights as functions of time, InkFeatures (the inside of StateLayer, not for apps) is
# what a state layer shows at a moment, and statelayer.frag draws it.
material3_add_part(
    SOURCES inkripple.h inkripple.cpp inkfeatures.h inkfeatures.cpp
    QML_FILES StateLayer.qml
    SHADERS statelayer.frag
)
