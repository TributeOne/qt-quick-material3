# SPDX-License-Identifier: BSD-3-Clause
# The list tiles: the extra types ListTile, SwitchListTile, CheckboxListTile and RadioListTile.
# Helpers, not for apps: ListTileLayout (listtilelayout.h), the source's layout of a tile as a
# function of numbers; ListTileContent, the texts and the items beside them, placed by that
# layout; ListTileTexts (listtiletexts.h), what that item is: the colors of the texts and their
# fade; ListTileLabel (listtilelabel_p.h), the style of a Label beside them, and ListTileIcon
# (listtileicon_p.h), the color of an Icon in the tile;
# ListTileBackground, the fill and the feedback of the states; PressBlocker
# (pressblocker.h), which keeps the presses from a tile without a tap. SwitchListTile draws
# the SwitchIndicator of the part switch, CheckboxListTile the CheckBoxIndicator of the
# part checkbox, RadioListTile the RadioIndicator of the part radio. The container of all
# but SwitchListTile is a ListTileSurface (listtilesurface.h), which makes the feedback, a
# ListTileInk, with the first hover, focus or press. The style's ItemDelegate (part itemdelegate)
# uses ListTileContent, ListTileSurface and PressBlocker as well.
material3_add_part(
    SOURCES
        listtileicon_p.h listtileicon.cpp
        listtilelabel_p.h listtilelabel.cpp
        listtilelayout.h listtilelayout.cpp
        listtilesurface.h listtilesurface.cpp
        listtiletexts.h listtiletexts.cpp
        pressblocker.h pressblocker.cpp
    QML_FILES
        CheckboxListTile.qml
        ListTile.qml
        ListTileBackground.qml
        ListTileContent.qml
        ListTileInk.qml
        RadioListTile.qml
        SwitchListTile.qml
)
