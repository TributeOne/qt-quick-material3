# SPDX-License-Identifier: BSD-3-Clause
# The reorderable list: the extra types ReorderableListView, a ListView, and
# ReorderableDragStartListener and ReorderableDelayedDragStartListener
# (reorderabledragstartlistener.h), the handles of an app's own. Not for apps: ReorderArea
# (reorderarea.h), what follows the presses and moves the rows; reordermath.h, the places as
# functions; reordermotion.h, the shift of a row and what lies behind the dragged one;
# ReorderableListHandle, ReorderableListProxy and ReorderableListOverlay, the default handle, the
# default decorator and the popup of the dragged row.
material3_add_part(
    SOURCES
        reorderabledragstartlistener.h reorderabledragstartlistener.cpp
        reorderarea.h reorderarea.cpp
        reordermath.h reordermath.cpp
        reordermotion.h reordermotion.cpp
    QML_FILES
        ReorderableListHandle.qml
        ReorderableListOverlay.qml
        ReorderableListProxy.qml
        ReorderableListView.qml
)
