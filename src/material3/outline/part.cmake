# SPDX-License-Identifier: BSD-3-Clause
# The outline of a rounded rectangle: the type Outline, which outlined controls put over
# their fill. outlinecoverage.h is how much of a device pixel the stroke covers, the way the
# source's Skia draws it, OutlineShape (the inside of Outline, not for apps) computes the
# geometry in device pixels, and outline.frag draws it with the same formula.
material3_add_part(
    SOURCES outlinecoverage.h outlinecoverage.cpp outlineshape.h outlineshape.cpp
    QML_FILES Outline.qml
    SHADERS outline.frag
)
