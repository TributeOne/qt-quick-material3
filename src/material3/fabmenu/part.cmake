# SPDX-License-Identifier: BSD-3-Clause
# From Compose Material 3 (docs/decisions/0032): the FAB menu of Material 3 Expressive, the
# extra types FloatingActionButtonMenu on Item, FloatingActionButtonMenuItem and
# ToggleFloatingActionButton, each on the Button of QtQuick.Templates. Not for apps:
# FabMenuLayout (fabmenulayout.h), the item the menu is built on, which places the items and
# the button and lets the items come and go, FabMenuStagger (fabmenustagger.h), the count by
# which they come one after the other, and ToggleFabMotion (togglefabmotion.h), the checked
# progress of the button.
material3_add_part(
    SOURCES
        fabmenustagger.h fabmenustagger.cpp
        fabmenulayout.h fabmenulayout.cpp
        togglefabmotion.h togglefabmotion.cpp
    QML_FILES
        FloatingActionButtonMenu.qml
        FloatingActionButtonMenuItem.qml
        ToggleFloatingActionButton.qml
)
