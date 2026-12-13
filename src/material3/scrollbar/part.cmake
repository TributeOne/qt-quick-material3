# SPDX-License-Identifier: BSD-3-Clause
# The scroll bar: the style's controls ScrollIndicator and ScrollBar. Helpers, not for apps:
# scrollbargeometry.h, the bar's places, sizes and colors as functions; ScrollbarLook
# (scrollbarlook.h), which shows them and says when; ScrollbarInput (scrollbarinput.h), the
# presses of a ScrollBar, with ScrollbarFinger; ScrollbarThumb and ScrollbarTrack, made when they are first seen.
material3_add_part(
    SOURCES
        scrollbargeometry.h scrollbargeometry.cpp
        scrollbarinput.h scrollbarinput.cpp
        scrollbarlook.h scrollbarlook.cpp
    QML_FILES
        ScrollBar.qml
        ScrollIndicator.qml
        ScrollbarFinger.qml
        ScrollbarThumb.qml
        ScrollbarTrack.qml
)
