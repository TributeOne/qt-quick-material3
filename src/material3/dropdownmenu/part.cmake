# SPDX-License-Identifier: BSD-3-Clause
# The dropdown menu: the extra type DropdownMenu, a text field with a menu of its choices, and
# DropdownMenuEntry, the description of one. Helpers, not for apps: DropdownMenuItem, an entry in
# the menu; DropdownMenuParts, the filter, the search and the widths as functions.
material3_add_part(
    QML_FILES
        DropdownMenu.qml
        DropdownMenuEntry.qml
        DropdownMenuItem.qml
    QML_SINGLETONS DropdownMenuParts.qml
)
