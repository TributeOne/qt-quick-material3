# SPDX-License-Identifier: BSD-3-Clause
# The text field: the style's TextField with the source's input decoration. The other files
# are its inside and not for apps: TextFieldDecoration (the layout, the label, the hint, the
# helper and error text, the icons) and TextFieldCursor. They are separate so that a text
# area can use them. The outline of an outlined field is the module's Outline.
material3_add_part(
    QML_FILES TextField.qml TextFieldDecoration.qml TextFieldCursor.qml
)
