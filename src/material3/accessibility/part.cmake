# SPDX-License-Identifier: BSD-3-Clause
# Not for apps: the singleton FadedIn, with which a popup whose contents fade in tells iOS
# that they are there, and TellsChecked, with which a button that is selected or not tells
# each platform so in the way it hears.
material3_add_part(
    SOURCES fadedin.h fadedin.cpp
    QML_FILES TellsChecked.qml
)
