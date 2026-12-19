# SPDX-License-Identifier: BSD-3-Clause
# The navigation bar: the extra types NavigationBar on the TabBar of QtQuick.Templates and
# NavigationDestination on its TabButton. Not for apps: NavigationMotion (navigationmotion.h),
# what moves in a destination, with the curve and the rules as functions.
material3_add_part(
    SOURCES navigationmotion.h navigationmotion.cpp
    QML_FILES
        NavigationBar.qml
        NavigationDestination.qml
)
