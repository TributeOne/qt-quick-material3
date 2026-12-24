# SPDX-License-Identifier: BSD-3-Clause
# The sheet that is dragged between sizes: the extra type DraggableScrollableSheet on Item,
# from the widgets library of the framework (docs/decisions/0031). Not for apps:
# draggablesheetextent.h (the singleton DraggableSheetExtent: its numbers as functions).
material3_add_part(
    SOURCES draggablesheetextent.h draggablesheetextent.cpp
    QML_FILES DraggableScrollableSheet.qml
)
