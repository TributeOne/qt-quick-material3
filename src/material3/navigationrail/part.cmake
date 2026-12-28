# SPDX-License-Identifier: BSD-3-Clause
# The navigation rail: the extra types NavigationRail on the Pane of QtQuick.Templates and
# NavigationRailDestination on its TabButton. Not for apps: NavigationRailDestinations
# (navigationraildestinations.h), the column of the destinations with the choice and the way
# between the rail's two widths. What moves in a destination and its icon box are the
# navigation bar's (navigationbar).
material3_add_part(
    SOURCES navigationraildestinations.h navigationraildestinations.cpp
    QML_FILES
        NavigationRail.qml
        NavigationRailDestination.qml
)
