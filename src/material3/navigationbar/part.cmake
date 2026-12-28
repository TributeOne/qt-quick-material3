# SPDX-License-Identifier: BSD-3-Clause
# The navigation bar: the extra types NavigationBar on the TabBar of QtQuick.Templates and
# NavigationDestination on its TabButton. Not for apps, and shared with the part navigationrail:
# NavigationMotion (navigationmotion.h), what moves in a destination, with the curves and the
# rules as functions, and NavigationIcon, the icon box with the indicator and the ink.
material3_add_part(
    SOURCES navigationmotion.h navigationmotion.cpp
    QML_FILES
        NavigationBar.qml
        NavigationDestination.qml
        NavigationIcon.qml
)
