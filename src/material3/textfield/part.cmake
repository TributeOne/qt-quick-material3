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
# TextSelectionHandles is what the gestures do for the style's handles and toolbar of a selection,
# TextSelectionHandle one handle, TextSelectionToolbar the toolbar of a finger,
# DesktopTextSelectionToolbar the menu of a pointer, and TextSelectionToolbarButton a button of
# either. ClipboardStatus tells their Paste button whether there is a text to paste.
# TextMagnifier is the magnifier of a selection, drawn by magnifier.frag, and LongPressDrag the
# finger of a long press held on a text. On iOS the selection has cupertino_ui's parts instead
# (decision 0024): TextSelectionHandle drawn as its handle, CupertinoTextMagnifier and
# CupertinoTextSelectionToolbar with CupertinoTextSelectionToolbarButton, both drawn with
# cupertinoshape.frag; or the system's loupe and edit menu that a tool shows (Theme). On macOS
# CupertinoDesktopTextSelectionToolbar with its button, and MouseSelection, what the mouse does
# beyond Qt's own selection.
#
# On iOS, ClipboardStatus asks UIKit's pasteboard through the Objective-C runtime, the style's
# only code that talks to iOS directly: UIKit is linked for iOS only, so that its class is there.
# On Android it asks ClipboardManager through Qt's JNI classes, which need nothing linked.
set(textfield_platform_libraries "")
if(IOS)
    set(textfield_platform_libraries "-framework UIKit")
endif()
material3_add_part(
    SOURCES passwordentry.h passwordentry.cpp composedtext.h composedtext.cpp
        pressoutside.h pressoutside.cpp linelayout.h linelayout.cpp
        editorlines.h editorlines.cpp editorelement.h editorelement.cpp
        editorhints.h editorhints.cpp clipboardstatus.h clipboardstatus.cpp
        longpressdrag.h longpressdrag.cpp mouseselection.h mouseselection.cpp
    PRIVATE_LIBRARIES ${textfield_platform_libraries}
    QML_FILES TextField.qml MultilineTextField.qml SelectableText.qml TextFieldDecoration.qml
        TextSelectionHandles.qml TextSelectionHandle.qml TextSelectionToolbar.qml
        DesktopTextSelectionToolbar.qml TextSelectionToolbarButton.qml
        TextFieldContainer.qml TextFieldCursor.qml TextMagnifier.qml
        CupertinoTextMagnifier.qml CupertinoTextSelectionToolbar.qml
        CupertinoTextSelectionToolbarButton.qml
        CupertinoDesktopTextSelectionToolbar.qml CupertinoDesktopTextSelectionToolbarButton.qml
    QML_DEPENDENCIES QtQuick.Shapes
    SHADERS magnifier.frag cupertinoshape.frag
)
