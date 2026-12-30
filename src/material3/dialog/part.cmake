# SPDX-License-Identifier: BSD-3-Clause
# The dialog: the style's Dialog and DialogButtonBox and the extra types AlertDialog,
# SimpleDialog and SimpleDialogOption. Not for apps: DialogHeader (icon and title), DialogBarrier
# (the scrim), simpledialogrows.h (SimpleDialogRows, which places the rows of a SimpleDialog),
# pointermask.h (PointerMask, which keeps the pointer from what is in an item),
# dialogsizemotion.h (DialogSizeMotion, the size of a dialog on the way to another one),
# dialogbuttonboxlayout.h (DialogButtonBoxLayout, which places the buttons of the box) and
# dialogorder.h (the singleton DialogOrder, which puts the footer last).
material3_add_part(
    SOURCES
        dialogbuttonboxlayout.h dialogbuttonboxlayout.cpp
        dialogorder.h dialogorder.cpp
        dialogsizemotion.h dialogsizemotion.cpp
        pointermask.h
        simpledialogrows.h simpledialogrows.cpp
    QML_FILES
        Dialog.qml
        DialogButtonBox.qml
        AlertDialog.qml
        SimpleDialog.qml
        SimpleDialogOption.qml
        DialogHeader.qml
        DialogBarrier.qml
)
