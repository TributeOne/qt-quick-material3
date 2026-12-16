// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its SelectableText (selectable_text.dart:156).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A text to read, of which a part can be selected and copied: the source's SelectableText.
//
//     SelectableText {
//         width: parent.width
//         text: song.lyrics
//         font: Theme.textTheme.bodyLarge.font
//         lineHeight: Theme.textTheme.bodyLarge.lineHeight
//     }
//
// It is plain text that wraps, and looks like the style's Label: without more it has the
// inherited font, the color onSurface and bodyMedium's line height. lineHeight is the source's
// height of a style, the multiple of the font's size (lineHeight of a textStyle), and not the
// pixels a Label takes; the lines are as high as that Label's, whole pixels.
//
// It is Qt's TextArea, read-only: a mouse selects by a drag, a double click a word, and the
// platform's keys select all and copy; selectedText, select(), copy() and deselect() are there
// for the app. A drag of a finger scrolls the page around it. Where the platform offers handles
// and a menu for a text that can only be read, as Qt's plugin for iOS does, it has them, unless
// Theme.selectionControls is Theme.StyleControls (the style's are not ported yet).
//
// selectionColor is the primary color at 40 % (selectable_text.dart:739-750), and the letters
// keep their color. Another press or focus elsewhere that takes the focus ends the selection.
//
// For assistive technology it is a static text with the text as its name.
//
// A text without a width is as wide as its longest line. Such a text of several paragraphs that
// is written from right to left has them at the left; give it a width.
//
// Known deviations from the source: the highlight is Qt's, as high as the letters, so that there
// is a gap between two lines. The arrow keys with Shift change no selection unless the app sets
// selectByKeyboard. A press beside it on something that takes no focus leaves the selection.
// Not ported: rich text, maxLines, textAlign (Qt's horizontalAlignment is there), showCursor.
T.TextArea {
    id: control

    // The height of a line as a multiple of the font's size
    property real lineHeight: control.Theme.textTheme.bodyMedium.lineHeight

    // The width of the text in one line; the text and the font are named for the binding
    function widthOf(text: string, font: font): real {
        return lines.naturalWidth();
    }

    implicitWidth: Math.ceil(control.widthOf(control.text, control.font)) + control.leftPadding + control.rightPadding
    implicitHeight: control.contentHeight + control.topPadding + control.bottomPadding

    color: control.Theme.colorScheme.onSurface
    // selectable_text.dart:739-750
    selectionColor: Qt.alpha(control.Theme.colorScheme.primary, 0.4)
    selectedTextColor: control.color

    readOnly: true
    textFormat: TextEdit.PlainText
    wrapMode: TextEdit.Wrap
    // TextAlign.start, by the layout and not by the letters: Qt turns the side round in a
    // mirrored layout
    horizontalAlignment: TextEdit.AlignLeft

    Accessible.role: Accessible.StaticText
    Accessible.name: control.text
    Accessible.readOnly: true

    // Qt sets the height of the first letters' baseline in a line of the font's own height, after
    // each change
    onBaselineOffsetChanged: {
        const baseline = control.topPadding + lines.firstBaseline();
        if (Math.abs(control.baselineOffset - baseline) > 0.001)
            control.baselineOffset = baseline;
    }

    EditorLines {
        id: lines

        lineHeight: control.lineHeight
        editor: control
    }

    // No selection UI of the platform with the style's controls (editorhints.h)
    EditorHints {
        target: control
        hints: control.Theme.selectionControls === Theme.StyleControls ? Qt.ImhNoEditMenu | Qt.ImhNoTextHandles : 0
    }
}
