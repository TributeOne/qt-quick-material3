# SPDX-License-Identifier: BSD-3-Clause
# The expansion tile: the extra type ExpansionTile. Not for apps: ExpansionFrame
# (expansionframe.h), the item it is: the ListTile at the top, the content that is made when it
# opens, the two lines, and the motion.
material3_add_part(
    SOURCES expansionframe.h expansionframe.cpp
    QML_FILES ExpansionTile.qml
)
