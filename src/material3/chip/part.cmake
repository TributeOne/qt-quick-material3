# SPDX-License-Identifier: BSD-3-Clause
# The chips: the extra types Chip, ActionChip, ChoiceChip, FilterChip and InputChip. Each is a
# RawChip with defaults of its own, and that is not for apps, as the helpers are not:
# ChipDefaults, the colors and the elevations for the states; ChipContainer, the surface, the
# fill, the side and the shadow of a press or of an elevated chip (an ElevationShadow of the
# part shadow, made when there is one to see), with ChipInk, the feedback of the states, which
# it makes with the first hover, focus or press; ChipContent, the label, the avatar and the
# check mark, placed by ChipLayout (chiplayout.h), the source's layout of a chip as a function
# of numbers, and moved by ChipMotion (chipmotion.h), what moves in a chip, with the curves as
# functions. The check mark is drawn with Qt Quick Shapes, as the filled outline of its stroke
# (CheckMarkOutline of the part checkbox). ChipDeleteButton, the button over the end of a chip
# that can be deleted, with ChipDeleteInk, the feedback of its states. A chip that takes no tap
# keeps the presses from its template with the PressBlocker of the part listtile.
find_package(Qt6 REQUIRED COMPONENTS QuickShapes)

material3_add_part(
    SOURCES
        chiplayout.h chiplayout.cpp
        chipmotion.h chipmotion.cpp
    QML_FILES
        ActionChip.qml
        Chip.qml
        ChipContainer.qml
        ChipContent.qml
        ChipDefaults.qml
        ChipDeleteButton.qml
        ChipDeleteInk.qml
        ChipInk.qml
        ChoiceChip.qml
        FilterChip.qml
        InputChip.qml
        PassiveChip.qml
        RawChip.qml
    QML_DEPENDENCIES QtQuick.Shapes
)
