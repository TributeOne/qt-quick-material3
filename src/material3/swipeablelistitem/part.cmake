# SPDX-License-Identifier: BSD-3-Clause
# The swipeable list item, from Material's Android library (docs/decisions/0025): the extra
# types SwipeableListItem, a row whose content is swiped sideways to reveal buttons, and
# ListItemRevealLayout, the buttons of one side. Not for apps: SwipeMotion (swipemotion.h),
# the thresholds, the slides and the reveal as functions; SwipeArea (swipearea.h), the item
# that follows the presses on the row, on the style's DragFilter. The reveal layout reads its
# buttons' margins from Qt Quick Layouts' attached Layout properties.
find_package(Qt6 REQUIRED COMPONENTS QuickLayouts)

material3_add_part(
    SOURCES
        swipemotion.h swipemotion.cpp
        swipearea.h swipearea.cpp
    QML_FILES
        SwipeableListItem.qml
        ListItemRevealLayout.qml
    QML_DEPENDENCIES QtQuick.Layouts
)
