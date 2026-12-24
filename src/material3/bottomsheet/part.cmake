# SPDX-License-Identifier: BSD-3-Clause
# The bottom sheets: the extra type BottomSheet on the Popup of QtQuick.Templates, the
# source's modal bottom sheet, and the extra type StandardBottomSheet on Item, the persistent
# bottom sheet of its Scaffold. Not for apps: BottomSheetSurface, the surface of both with
# the drag handle, and bottomsheetmotion.h (the singleton BottomSheetMotion: the motion as
# functions).
material3_add_part(
    SOURCES bottomsheetmotion.h bottomsheetmotion.cpp
    QML_FILES BottomSheet.qml BottomSheetSurface.qml StandardBottomSheet.qml
)
