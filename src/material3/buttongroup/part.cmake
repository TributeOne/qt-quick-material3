# SPDX-License-Identifier: BSD-3-Clause
# The extra type MaterialButtonGroup, the button group of Material 3 Expressive from Compose
# Material 3 (docs/decisions/0032), standard and connected, and the attached type
# ButtonGroupItem of its children. Not for apps: ButtonGroupLayout (buttongrouplayout.h), the
# item it is built on, and its arithmetic as functions with the pressed animation of a child
# (buttongroupmeasure.h).
material3_add_part(
    SOURCES
        buttongroupmeasure.h buttongroupmeasure.cpp
        buttongrouplayout.h buttongrouplayout.cpp
    QML_FILES MaterialButtonGroup.qml
)
