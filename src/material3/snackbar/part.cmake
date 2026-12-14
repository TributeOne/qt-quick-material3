# SPDX-License-Identifier: BSD-3-Clause
# The snack bar: the extra types SnackBar on the Popup of QtQuick.Templates and
# SnackBarMessenger, the queue of messages. Not for apps: snackbarmotion.h (the singleton
# SnackBarMotion: the entrance and the exit as functions), SnackBarMargin (the type of
# SnackBar.margin) and itemparent.h (ItemParent, what the messenger is made of: an object that
# knows the item it is declared in).
material3_add_part(
    SOURCES itemparent.h itemparent.cpp snackbarmotion.h snackbarmotion.cpp
    QML_FILES SnackBar.qml SnackBarMargin.qml SnackBarMessenger.qml
)
