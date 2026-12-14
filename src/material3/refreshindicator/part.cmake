# SPDX-License-Identifier: BSD-3-Clause
# The extra type RefreshIndicator. Helpers, not for apps: refreshcircle.h, what its circle paints
# as functions of the pull and of time; RefreshPull (refreshpull.h), when it comes, refreshes and
# goes; RefreshProgressIndicator, the circle.
material3_add_part(
    SOURCES
        refreshcircle.h refreshcircle.cpp
        refreshpull.h refreshpull.cpp
    QML_FILES
        RefreshIndicator.qml
        RefreshProgressIndicator.qml
    QML_DEPENDENCIES QtQuick.Shapes
)
