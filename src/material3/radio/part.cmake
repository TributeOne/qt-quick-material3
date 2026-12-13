# SPDX-License-Identifier: BSD-3-Clause
# The radio button: the style's control RadioButton. Helpers, not for apps: RadioIndicator, the
# picture of the radio button, on RadioLook (radiolook.h), which says what it shows and makes
# the dot and the reaction when they are first seen; RadioChoice (radiochoice.h), the keyboard of
# a group. RadioListTile of the part listtile uses them too.
material3_add_part(
    SOURCES
        radiolook.h radiolook.cpp
        radiochoice.h radiochoice.cpp
    QML_FILES
        RadioButton.qml
        RadioIndicator.qml
)
