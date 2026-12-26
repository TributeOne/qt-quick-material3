# SPDX-License-Identifier: BSD-3-Clause
# The loading indicator of Material 3 Expressive: the type LoadingIndicator.
# loadingindicatormotion.h is what it paints as functions of its value and of time, with the
# type its QML file reads it through (not for apps). It draws its shape with Qt Quick Shapes.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES loadingindicatormotion.h loadingindicatormotion.cpp
    QML_FILES LoadingIndicator.qml
    QML_DEPENDENCIES QtQuick.Shapes
    # the pose and the turned circle are the original's digit by digit
    NO_FP_CONTRACT_SOURCES loadingindicatormotion.cpp
)
