# SPDX-License-Identifier: BSD-3-Clause
# The search bar: the extra type SearchBar on the TextField of QtQuick.Templates, the pill bar of
# the source's SearchBar. It is built of the inside of the part textfield (TextFieldCursor,
# TextSelectionHandles, PressOutside, EditorHints) and of CaretReveal, the way the style's
# TextField is. And the extra type SearchAnchor on Item with the search view it opens, whose
# header is a SearchBar. Not for apps: SearchBarConstraints (the type of SearchBar.constraints and
# SearchAnchor.viewConstraints), SearchViewContent (what the view shows) and searchviewmotion.h
# (the singleton SearchViewMotion: its motion and its place as functions).
material3_add_part(
    SOURCES searchviewmotion.h searchviewmotion.cpp
    QML_FILES SearchAnchor.qml SearchBar.qml SearchBarConstraints.qml SearchViewContent.qml
)
