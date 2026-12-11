# SPDX-License-Identifier: BSD-3-Clause
# The popup menu: the style's Menu, MenuItem and MenuSeparator, and the extra type
# PopupMenuButton. Not for apps: MenuEntries (the menu's list), menumotion.h (the
# singleton MenuMotion: the opening, the closing and the rule of the width as functions)
# and menuentrytracker.h (which entries are shown).
material3_add_part(
    SOURCES
        menumotion.h menumotion.cpp
        menuentrytracker.h menuentrytracker.cpp
    QML_FILES
        Menu.qml
        MenuEntries.qml
        MenuItem.qml
        MenuSeparator.qml
        PopupMenuButton.qml
)
