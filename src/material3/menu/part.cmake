# SPDX-License-Identifier: BSD-3-Clause
# Menus: the style's Menu, MenuItem, MenuSeparator, MenuBar and MenuBarItem, and the extra types
# PopupMenuButton, MenuAnchor and MenuGroup (menugroup.h). What submenus, menu bars and menu
# anchors have beyond a popup menu is in menupanel.h (the singleton MenuPanel: their place,
# paddings and the texts of shortcuts, as functions), MenuPanelContent and MenuPanelInk.
# Not for apps: MenuEntries (the menu's list),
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
        menupanel.h menupanel.cpp
        menushapemotion.h menushapemotion.cpp
    QML_FILES
        Menu.qml
        MenuAnchor.qml
        MenuBar.qml
        MenuBarItem.qml
        MenuEntries.qml
        MenuGroupEdge.qml
        MenuGroupSurface.qml
        MenuGroupTitle.qml
        MenuItemContainer.qml
        MenuItemContent.qml
        MenuSurfaces.qml
        MenuItem.qml
        MenuPanelContent.qml
        MenuPanelInk.qml
        MenuSeparator.qml
        PopupMenuButton.qml
    QML_SINGLETONS MenuParts.qml
)
