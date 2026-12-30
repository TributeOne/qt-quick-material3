// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages) and the Flutter framework
// (https://github.com/flutter/flutter): the cursor a TextField of the Material library
// asks for (text_field.dart) and how the framework's editable draws and blinks it. The
// framework's lines below were read in the version 3.41.7, which is older than the one this
// project is pinned to (cmake/SourcePin.cmake), and are written with that version.
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The cursor of the style's TextField and MultilineTextField, the cursorDelegate of their
// inputs, and nothing an app uses: it may change with them at any time. A TextInput and a
// TextEdit have no type in common that has a cursor, so the field tells what its input knows.
// The input gives the delegate the place of its own cursor, at the top of the letters; what is
// drawn is centered on the line around them.
//
// - On iOS and macOS (Theme.platform) the cursor is 2 higher than the line and has round
//   ends (text_field.dart:1641, :1656; flutter 3.41.7:
//   packages/flutter/lib/src/rendering/editable.dart:2323-2325, :1833-1842), and it stands
//   2 pixels of the screen before its place (text_field.dart:1642, :1657,
//   selectable_text.dart:35), but not before the start of the input: in the original's
//   pictures the cursor of an empty field begins where the input begins.
// - On the other platforms it has square ends and is as high as the line (flutter 3.41.7:
//   packages/flutter/lib/src/rendering/editable.dart:2326-2335, :1843-1858). No picture of
//   the original shows it; the height follows from the lines read and is not measured.
//
// It blinks with Qt Quick animations only, so that a scene's clock can be stepped, in the
// time of Application.styleHints.cursorFlashTime: half of it on, half of it off (flutter
// 3.41.7: packages/flutter/lib/src/widgets/editable_text.dart:109 has 500 ms for each,
// which is the flash time of 1000 ms most platforms have). On iOS the opacity goes in
// steps (text_field.dart:1635; flutter 3.41.7:
// packages/flutter/lib/src/widgets/editable_text.dart:514-526). With a flash time of 0 the
// cursor does not blink and is fully opaque.
//
// While a long press on iOS floats a cursor (TextSelectionHandles.qml, floatingState), this one
// does not blink and is drawn in CupertinoColors.inactiveGray, the backgroundCursorColor of
// material_ui's fields (text_field.dart:1774, selectable_text.dart:800; cupertino_ui:
// colors.dart:114-118, passed on unresolved, so its light color; flutter:
// rendering/editable.dart:3063-3076), and not at all where it is near the floating one or while
// that goes back (:3027-3041, :2563).
//
// Differences from the source: there the cursor is painted below the text on the
// platforms other than iOS and macOS (text_field.dart:1672, :1683, :1703); here it is
// always above.
Item {
    id: root

    // Where Qt places a cursor delegate: at its input's cursor rectangle, in the input's
    // coordinates (qquicktextinput.cpp:2941-2945). Qt places it only when it announces a
    // new rectangle, and an input method's reset does not: on iOS the reset reaches a field
    // that is about to get the focus with an empty preedit text and a text format, Qt clears
    // the layout with the formats, makes the delegate at the empty rectangle of the cleared
    // layout and builds the layout again without placing the delegate
    // (qquicktextinput.cpp:3695-3710, :859-871; qquicktextutil.cpp:15-29). The rectangle is
    // computed when it is read, so it is right once the text is laid out again, which
    // changes the display text; the delegate follows it here as well.
    required property rect place
    // The cursor's position in the text
    required property int position
    // Whether the input shows a cursor: the source shows none beside a selection, and Qt none
    // in a field that is read only
    required property bool shown
    // Where the input's text begins, in the input's coordinates
    property real start: 0
    // text_field.dart:312
    property real cursorWidth: 2
    property color color
    // The height of the input's line, and what it has above the letters
    property real lineHeight
    property real leading
    // text_field.dart:313, in the middle of the line
    property real cursorHeight: root.lineHeight
    // The floating cursor of a long press: 0 none, 1 floating, 2 going back; and whether it is
    // near this one
    property int floating: 0
    property bool nearFloating: false

    readonly property bool cupertino: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS
    // The cursor while one floats: CupertinoColors.inactiveGray (see above), on iOS a neutral
    // (176, 176, 176): native, measured on iOS against UITextView
    readonly property color ghostColor: root.Theme.platform === Theme.IOS ? Qt.rgba(176 / 255, 176 / 255, 176 / 255, 1) : "#999999"
    readonly property int flashTime: Application.styleHints.cursorFlashTime
    readonly property bool blinking: root.shown && root.flashTime > 0 && root.floating !== 1
    // iOSHorizontalOffset (selectable_text.dart:35), in pixels of the screen
    readonly property real offset: root.cupertino ? Math.max(-2 / Screen.devicePixelRatio, root.start - root.x) : 0

    // What is drawn, for tests
    readonly property Item caretItem: caret

    function restart() {
        caret.opacity = 1;
        if (steps.running)
            steps.restart();
        if (onOff.running)
            onOff.restart();
    }

    width: root.cursorWidth

    onBlinkingChanged: caret.opacity = 1
    // the cursor is shown whole when it moves, and the blinking begins again
    onPositionChanged: root.restart()

    // A Binding, since Qt's own placing assigns the position and would end a plain binding
    Binding {
        root.x: root.place.x
        root.y: root.place.y
        root.height: root.place.height
    }

    Rectangle {
        id: caret

        // not the delegate itself, whose visible Qt's TextEdit writes when its text is long
        // and scrolled (qquicktextedit.cpp, transformChanged())
        visible: root.shown && root.floating !== 2 && !(root.floating === 1 && root.nearFloating)
        x: root.offset
        // in the middle of the line, whose top is the leading above this item
        y: -root.leading + (root.lineHeight - caret.height) / 2
        width: root.cursorWidth
        // while the cursor floats, as high as cursorHeight on iOS: native, measured on iOS against UITextView
        height: root.cupertino && root.floating !== 1 ? root.cursorHeight + 2 : root.cursorHeight
        radius: root.cupertino ? 2 : 0
        color: root.floating === 1 ? root.ghostColor : root.color
    }

    SequentialAnimation {
        id: onOff

        running: root.blinking && root.Theme.platform !== Theme.IOS
        loops: Animation.Infinite

        PropertyAction {
            target: caret
            property: "opacity"
            value: 1
        }

        PauseAnimation {
            duration: root.flashTime / 2
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0
        }

        PauseAnimation {
            duration: root.flashTime / 2
        }
    }

    // The key frames of the cursor of iOS, each value held until the next one: 1 from 0,
    // 0.75 from 0.5375 of the period, 0.5 from 0.575, 0.25 from 0.6125, 0 from 0.65, 0.25
    // from 0.8875, 0.5 from 0.925, 0.75 from 0.9625 and 1 again at the end
    SequentialAnimation {
        id: steps

        running: root.blinking && root.Theme.platform === Theme.IOS
        loops: Animation.Infinite

        PropertyAction {
            target: caret
            property: "opacity"
            value: 1
        }

        PauseAnimation {
            duration: root.flashTime * 0.5375
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0.75
        }

        PauseAnimation {
            duration: root.flashTime * 0.0375
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0.5
        }

        PauseAnimation {
            duration: root.flashTime * 0.0375
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0.25
        }

        PauseAnimation {
            duration: root.flashTime * 0.0375
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0
        }

        PauseAnimation {
            duration: root.flashTime * 0.2375
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0.25
        }

        PauseAnimation {
            duration: root.flashTime * 0.0375
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0.5
        }

        PauseAnimation {
            duration: root.flashTime * 0.0375
        }

        PropertyAction {
            target: caret
            property: "opacity"
            value: 0.75
        }

        PauseAnimation {
            duration: root.flashTime * 0.0375
        }
    }
}
