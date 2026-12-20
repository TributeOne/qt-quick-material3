# SPDX-License-Identifier: BSD-3-Clause
# The search bar: the extra type SearchBar on the TextField of QtQuick.Templates, the pill bar of
# the source's SearchBar without its search view. It is built of the inside of the part textfield
# (TextFieldCursor, TextSelectionHandles, PressOutside, EditorHints) and of CaretReveal, the way
# the style's TextField is. Not for apps: SearchBarConstraints (the type of SearchBar.constraints).
material3_add_part(
    QML_FILES SearchBar.qml SearchBarConstraints.qml
)
