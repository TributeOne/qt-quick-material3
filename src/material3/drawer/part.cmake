# SPDX-License-Identifier: BSD-3-Clause
# The modal drawer: Drawer on the Popup of QtQuick.Templates, the source's Drawer with its
# DrawerController. Not for apps: DrawerDrag, the drags that open and close it, and
# drawermotion.h (DrawerMotion: how far it is out, and its flings and springs).
material3_add_part(
    SOURCES drawermotion.h drawermotion.cpp
    QML_FILES Drawer.qml DrawerDrag.qml
)
