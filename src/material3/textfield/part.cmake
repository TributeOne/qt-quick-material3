# SPDX-License-Identifier: BSD-3-Clause
# The text field: the style's TextField with the source's input decoration. The other files
# are its inside and not for apps: TextFieldDecoration (the layout, the label, the hint, the
# helper and error text, the icons) and TextFieldCursor. They are separate so that a text
# area can use them. PasswordEntry makes iOS take a password field for one. The outline of
# an outlined field is the module's Outline. PressOutside has the field give up the focus when
# something else is pressed.
material3_add_part(
    SOURCES passwordentry.h passwordentry.cpp composedtext.h composedtext.cpp
        pressoutside.h pressoutside.cpp
    QML_FILES TextField.qml TextFieldDecoration.qml TextFieldCursor.qml
)
