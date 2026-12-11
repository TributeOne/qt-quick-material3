# SPDX-License-Identifier: BSD-3-Clause
# The snack bar: the extra type SnackBar on the Popup of QtQuick.Templates. Not for apps:
# snackbarmotion.h (the singleton SnackBarMotion: the entrance and the exit as functions)
# and SnackBarMargin (the type of SnackBar.margin).
material3_add_part(
    SOURCES snackbarmotion.h snackbarmotion.cpp
    QML_FILES SnackBar.qml SnackBarMargin.qml
)
