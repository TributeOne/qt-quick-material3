# SPDX-License-Identifier: BSD-3-Clause
# The progress indicators: the types LinearProgressIndicator and CircularProgressIndicator.
# progressmotion.h is what they paint as functions of their value and of time, with the
# two types the QML files read it through; ProgressSpan is a piece of the linear
# indicator's bar (all three not for apps). The circular indicator draws its arc with Qt
# Quick Shapes.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES progressmotion.h progressmotion.cpp
    QML_FILES
        LinearProgressIndicator.qml
        CircularProgressIndicator.qml
        ProgressSpan.qml
    QML_DEPENDENCIES QtQuick.Shapes
)
