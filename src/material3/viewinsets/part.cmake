# SPDX-License-Identifier: BSD-3-Clause
# The view insets: the singleton ViewInsets, the part of the window that the on-screen
# keyboard covers. Not for apps: keyboardroom.h (the attached KeyboardRoom, the mark of a
# Dialog that moves out of the keyboard's way by itself).
material3_add_part(
    SOURCES viewinsets.h viewinsets.cpp keyboardroom.h keyboardroom.cpp
)
