# SPDX-License-Identifier: BSD-3-Clause
# The wavy progress indicators of Material 3 Expressive, from Compose Material 3
# (docs/decisions/0032): the extra types LinearWavyProgressIndicator and
# CircularWavyProgressIndicator. Not for apps: wavyprogressgeometry.h, what they draw as
# functions of their numbers, and wavyprogressmotion.h, what moves in them as functions of
# time, with the two types their QML files read both through. They draw their paths with Qt
# Quick Shapes; the star of the circular one is made by the part polygon.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES
        wavyprogressgeometry.h wavyprogressgeometry.cpp
        wavyprogressmotion.h wavyprogressmotion.cpp
    QML_FILES
        LinearWavyProgressIndicator.qml
        CircularWavyProgressIndicator.qml
    QML_DEPENDENCIES QtQuick.Shapes
)
