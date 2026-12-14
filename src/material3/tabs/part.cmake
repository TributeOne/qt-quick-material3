# SPDX-License-Identifier: BSD-3-Clause
# The tabs: the style's controls TabBar and TabButton, and the extra type TabBarView with the
# attached type TabPage (tabpages.h) for its pages. Helpers, not for apps: tabmotion.h, the
# indicator, the colors and the scroll offset as functions of a place between two tabs;
# TabStrip and TabLook (tabstrip.h), which show them; TabPages (tabpages.h), what a TabBarView is
# built on.
material3_add_part(
    SOURCES
        tabmotion.h tabmotion.cpp
        tabpages.h tabpages.cpp
        tabstrip.h tabstrip.cpp
    QML_FILES
        TabBar.qml
        TabBarView.qml
        TabButton.qml
)
