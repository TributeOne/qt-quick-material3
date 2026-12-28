# SPDX-License-Identifier: BSD-3-Clause
# The popup menu: the style's Menu, MenuItem and MenuSeparator, and the extra types
# PopupMenuButton and MenuGroup (menugroup.h). Not for apps: MenuEntries (the menu's list),
# menumotion.h (the singleton MenuMotion: the opening, the closing and the rules of the width
# as functions), menuentrytracker.h (which entries are shown, and which groups they make) and
# menugroups.h with MenuGroupEdge (the entries of a MenuGroup among the menu's). What a menu
# has with Material 3 Expressive only, made on first need by the components of MenuParts:
# MenuSurfaces with MenuGroupSurface, MenuGroupTitle, MenuItemContainer and MenuItemContent,
# and menushapemotion.h, which moves them.
material3_add_part(
    SOURCES
        menumotion.h menumotion.cpp
        menuentrytracker.h menuentrytracker.cpp
        menugroup.h menugroup.cpp
        menugroups.h menugroups.cpp
        menushapemotion.h menushapemotion.cpp
    QML_FILES
        Menu.qml
        MenuEntries.qml
        MenuGroupEdge.qml
        MenuGroupSurface.qml
        MenuGroupTitle.qml
        MenuItemContainer.qml
        MenuItemContent.qml
        MenuSurfaces.qml
        MenuItem.qml
        MenuSeparator.qml
        PopupMenuButton.qml
    QML_SINGLETONS MenuParts.qml
)
