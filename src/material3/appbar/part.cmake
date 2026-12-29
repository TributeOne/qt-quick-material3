# SPDX-License-Identifier: BSD-3-Clause
# The app bar: the extra type AppBar on the ToolBar of QtQuick.Templates, and the extra
# types BackButton and CloseButton, the IconButtons the bar puts into its leading slot by
# itself and that an app may put there too. SliverAppBar, the bar that follows a list, small,
# medium or large, with FlexibleSpaceBar, what expands and collapses behind its toolbar, and
# FlexibleSpaceBarSettings, the extents it reads. Not for apps: SliverPersistentHeader, how high
# the bar is and where it stands while the list scrolls, and AppBarSliver, what a SliverAppBar
# tells the AppBar it is built on.
material3_add_part(
    SOURCES
        sliverpersistentheader.h
        sliverpersistentheader.cpp
    QML_FILES
        AppBar.qml
        AppBarSliver.qml
        BackButton.qml
        CloseButton.qml
        FlexibleSpaceBar.qml
        FlexibleSpaceBarSettings.qml
        SliverAppBar.qml
)
