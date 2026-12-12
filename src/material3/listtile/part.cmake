# SPDX-License-Identifier: BSD-3-Clause
# The list tiles: the extra types ListTile and SwitchListTile. Helpers, not for apps:
# ListTileLayout (listtilelayout.h), the source's layout of a tile as a function of
# numbers; ListTileContent, the texts and the items beside them, placed by that layout;
# ListTileBackground, the fill and the feedback of the states. SwitchListTile draws the
# SwitchIndicator of the part switch. The style's ItemDelegate (part itemdelegate) uses
# ListTileContent and ListTileBackground as well.
material3_add_part(
    SOURCES listtilelayout.h listtilelayout.cpp
    QML_FILES
        ListTile.qml
        ListTileBackground.qml
        ListTileContent.qml
        SwitchListTile.qml
)
