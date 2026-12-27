# SPDX-License-Identifier: BSD-3-Clause
# The extra type SplitButton, the split button of Material 3 Expressive from Compose Material 3
# (docs/decisions/0032): a leading button and a trailing button side by side. Not for apps:
# SplitButtonPart, one of the two buttons, SplitButtonDefaults (splitbuttondefaults.h), the
# numbers of a size as functions, and SplitButtonShape (splitbuttonshape.h), the shape of one
# of the buttons on its way.
material3_add_part(
    SOURCES
        splitbuttondefaults.h
        splitbuttonshape.h splitbuttonshape.cpp
    QML_FILES
        SplitButton.qml
        SplitButtonPart.qml
)
