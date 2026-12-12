# SPDX-License-Identifier: BSD-3-Clause
# The dialog: the style's Dialog and DialogButtonBox and the extra type AlertDialog. Not for
# apps: DialogHeader (icon and title), DialogBarrier (the scrim),
# dialogbuttonboxlayout.h (DialogButtonBoxLayout, which places the buttons of the box) and
# dialogorder.h (the singleton DialogOrder, which puts the footer last).
material3_add_part(
    SOURCES
        dialogbuttonboxlayout.h dialogbuttonboxlayout.cpp
        dialogorder.h dialogorder.cpp
    QML_FILES
        Dialog.qml
        DialogButtonBox.qml
        AlertDialog.qml
        DialogHeader.qml
        DialogBarrier.qml
)
