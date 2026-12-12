# SPDX-License-Identifier: BSD-3-Clause
# The bottom sheet: the extra type BottomSheet on the Popup of QtQuick.Templates, the
# source's modal bottom sheet. Not for apps: bottomsheetmotion.h (the singleton
# BottomSheetMotion: the motion as functions).
material3_add_part(
    SOURCES bottomsheetmotion.h bottomsheetmotion.cpp
    QML_FILES BottomSheet.qml
)
