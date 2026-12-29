// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its SelectableText (selectable_text.dart:156).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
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
// Theme.selectionControls is Theme.StyleControls: then a double tap and a long press of a finger
// select a word and show the source's two handles (on Android, Fuchsia and iOS) and its toolbar
// with Copy, Share (with Theme.selectionShare, see shareRequested()) and Select all, which is the
// source's menu on Fuchsia, Linux, macOS and Windows; a tap ends the selection, and there is no
// handle for a cursor. A secondary click shows the toolbar or the menu at the pointer
// (TextSelectionHandles.qml). Switching takes the style's away at once; the
// platform's follow from the next focus.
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

    // The drawn handles of a selection, as TextField has them; there is no collapsed one
    readonly property Item startHandleItem: handles.startHandleItem
    readonly property Item endHandleItem: handles.endHandleItem
    // The handles of a selection and what the taps and long presses do for them
    // (TextSelectionHandles.qml). Not for apps: the comparison's scenes reach their states through
    // it.
    readonly property alias selectionHandles: handles

    // The Share button of the selection's toolbar was pressed, with the selected text: Qt has no
    // way to share it, so the app does (Theme.selectionShare)
    signal shareRequested(string text)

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
        // the line of bodyMedium's font at a text scale, while the multiple is bodyMedium's
        // (decision 0026)
        textStyle: control.Theme.textTheme.bodyMedium
        editor: control
    }

    // The taps and long presses of a finger or a stylus, for the style's handles
    TapHandler {
        id: tap

        enabled: handles.gestures
        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
        // kLongPressTimeout (flutter: gestures/constants.dart:29)
        longPressThreshold: 0.5

        onTapped: handles.tapped(tap.point.position, tap.tapCount)
        onLongPressed: handles.longPressed(tap.point.position)
        onPressedChanged: {
            // the finger of a long press that is held is the handles' (LongPressDrag)
            if (!tap.pressed && !handles.longPressHeld)
                handles.released();
        }
    }

    // A secondary click of a mouse or a touchpad, for the style's toolbar or menu of a selection,
    // and the primary one, which takes them away (TextSelectionHandles.qml)
    TapHandler {
        id: secondaryTap

        enabled: handles.styleControls
        acceptedButtons: Qt.RightButton
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

        onTapped: handles.secondaryClicked(secondaryTap.point.pressPosition)
    }

    TapHandler {
        id: mouseTap

        enabled: handles.toolbarShowing
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad

        onPressedChanged: {
            if (mouseTap.pressed)
                handles.mousePressed();
        }
        onTapped: handles.mouseClicked()
    }

    // A drag of the selection brings its end into view in the Flickables around; a text that
    // can only be read scrolls nothing else (caretreveal.h). Only for the style's controls, and
    // only while it has the focus, as TextField's
    QtObject {
        id: reveal

        readonly property bool wanted: handles.styleControls && control.activeFocus
        property CaretReveal caretReveal: null

        onWantedChanged: {
            if (reveal.wanted) {
                reveal.caretReveal = revealComponent.createObject(control) as CaretReveal;
            } else if (reveal.caretReveal !== null) {
                // at once, it goes only later: two that follow one input stop each other
                reveal.caretReveal.input = null;
                reveal.caretReveal.destroy();
                reveal.caretReveal = null;
            }
        }
    }

    Component {
        id: revealComponent

        CaretReveal {
            input: control
        }
    }

    TextSelectionHandles {
        id: handles

        area: control
        lines: lines
        viewport: control
        caretReveal: reveal.caretReveal
        // the lines' height (EditorLines)
        lineHeight: control.Theme.textTheme.bodyMedium.pixelLineHeightFor(control.font.pixelSize, control.lineHeight)
        leading: (handles.lineHeight - (metrics.ascent + metrics.descent)) / 2
        collapsedHandle: false

        onShareRequested: text => control.shareRequested(text)
    }

    FontMetrics {
        id: metrics

        font: control.font
    }

    // No selection UI of the platform with the style's controls (editorhints.h)
    EditorHints {
        target: control
        hints: control.Theme.selectionControls === Theme.StyleControls ? Qt.ImhNoEditMenu | Qt.ImhNoTextHandles : 0
    }
}
