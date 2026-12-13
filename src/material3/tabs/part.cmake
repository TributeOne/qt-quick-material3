# SPDX-License-Identifier: BSD-3-Clause
# The tabs: the style's controls TabBar and TabButton. Helpers, not for apps: tabmotion.h, the
# indicator, the colors and the scroll offset as functions of a place between two tabs;
# TabStrip and TabLook (tabstrip.h), which show them.
material3_add_part(
    SOURCES
        tabmotion.h tabmotion.cpp
        tabstrip.h tabstrip.cpp
    QML_FILES
        TabBar.qml
        TabButton.qml
)
