# SPDX-License-Identifier: BSD-3-Clause
# The text fields: the style's TextField with the source's input decoration, and
# MultilineTextField, the same for several lines; and SelectableText, a text to read and select.
# The other files are their inside and not for apps: TextFieldDecoration (the layout, the label,
# the hint, the text before the input, the helper and error text, the icons), TextFieldContainer
# (the fill and the border) and TextFieldCursor. LineLayout gives the document of a TextEdit lines
# of the style's height, and EditorLines is what the two on a TextArea have otherwise than Qt's.
# EditorElement stands for the editor of a MultilineTextField before assistive technology on iOS.
# PasswordEntry makes iOS take a password field for one. The outline of an outlined field is the
# module's Outline. PressOutside has the field give up the focus when something else is pressed.
# EditorHints adds hints to what an input tells the input method (Theme.selectionControls).
# TextSelectionHandles is what a finger's gestures do for the style's handles of a selection, and
# TextSelectionHandle one of them.
material3_add_part(
    SOURCES passwordentry.h passwordentry.cpp composedtext.h composedtext.cpp
        pressoutside.h pressoutside.cpp linelayout.h linelayout.cpp
        editorlines.h editorlines.cpp editorelement.h editorelement.cpp
        editorhints.h editorhints.cpp
    QML_FILES TextField.qml MultilineTextField.qml SelectableText.qml TextFieldDecoration.qml
        TextSelectionHandles.qml TextSelectionHandle.qml
        TextFieldContainer.qml TextFieldCursor.qml
)
