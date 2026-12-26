# SPDX-License-Identifier: BSD-3-Clause
# The chips: the extra type FilterChip. Helpers, not for apps: ChipContainer, the surface, the
# fill, the side and the shadow of a press (an ElevationShadow of the part shadow, made when
# there is one to see), with ChipInk, the feedback of the states, which it makes with the first
# hover, focus or press; ChipContent, the label, the avatar and the
# check mark, placed by ChipLayout (chiplayout.h), the source's layout of a chip as a function
# of numbers, and moved by ChipMotion (chipmotion.h), what moves in a chip, with the curves as
# functions. The check mark is drawn with Qt Quick Shapes, as the filled outline of its stroke
# (CheckMarkOutline of the part checkbox). ChipDeleteButton, the button over the end of a chip
# that can be deleted, with ChipDeleteInk, the feedback of its states.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES
        chiplayout.h chiplayout.cpp
        chipmotion.h chipmotion.cpp
    QML_FILES
        ChipContainer.qml
        ChipContent.qml
        ChipDeleteButton.qml
        ChipDeleteInk.qml
        ChipInk.qml
        FilterChip.qml
    QML_DEPENDENCIES QtQuick.Shapes
)
