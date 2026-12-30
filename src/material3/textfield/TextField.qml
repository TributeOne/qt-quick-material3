// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its TextField (text_field.dart,
// generated/text_field_defaults_m3.g.dart) with the InputDecoration it is given
// (input_decorator.dart). Two rules come from the Flutter framework
// (https://github.com/flutter/flutter) and were read in its version 3.41.7, which is older
// than the one this project is pinned to (cmake/SourcePin.cmake); they are written with
// that version.
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A single line of text to edit, with the source's input decoration around it: an
// underline (the default), a fill, or an outline, a label that floats up when the field is
// focused or has text, a helper or an error text below, and an icon at either end.
//
//     TextField {
//         labelText: qsTr("Name")
//         helperText: qsTr("As it is shown to others")
//         border: TextField.Outline
//     }
//
// The decoration's properties have the names of the arguments of the source's
// InputDecoration (input_decorator.dart:2889) and lie on the field itself. A file that
// sets one of them imports Material3: with QtQuick.Controls alone the field works, but the
// tooling does not know the properties.
//
// What Qt's TextField has already keeps its name: placeholderText is the source's
// hintText, a hint that is there while the field is empty and does not float;
// placeholderTextColor is its color; the four paddings are where the text stands, and the
// label follows them; echoMode, maximumLength, readOnly and enabled are the source's
// obscureText, maxLength, readOnly and enabled.
//
// The field takes the width it is given. The source has no width of its own for it
// (input_decorator.dart:972-981) and none is made up here: the implicit width is that of
// the text or the hint with the paddings, as in Qt's Basic style, without a constant.
//
// The source has no ink on a text field: no state layer, no ripple, no focus highlight.
// Hovering shows as the theme's hover color blended over the fill of a filled field
// (input_decorator.dart:139, :2184-2189) and as the border's color (TextFieldDecoration.qml).
// What counts as hovering is a mouse over the field, never a finger that touches it
// (HoverSensor.qml).
//
// For assistive technology the field is one element: the label is its name, with the
// prefixText before it and the hint after it while the source reads them
// (TextFieldDecoration.qml, semanticName()), the error text or else the helper text its
// description, and a new error text is announced. An app's own Accessible.name or
// Accessible.description replaces these.
//
// The line that is edited stays in view: when the field gets the focus and when the user
// types, every Flickable around the field scrolls in 100 ms until the line shows with
// scrollPadding above and below, and it does so at once while the on-screen keyboard comes
// up (CaretReveal, caretreveal.h, with what it does differently from the source). The page
// has one thing to do, to give its Flickable a bottomMargin of what the keyboard covers of
// it, so that its last fields can come up that far.
//
// Parts, for measurement and tests: background is the container, which ends above the
// helper or error text, and the properties that end in Item below, each an item that is
// exactly the box of what it names, or null while the field has no such part.
//
// The highlight of a selection is drawn by the field, not by the template's text: the
// template's would end with the font's own height, where the source's reaches from the top
// of the letters to the bottom of the line. selectionColor is therefore transparent, and
// selectedTextColor is the text's color, which the source does not change either. The
// highlight is one box from the first selected position to the last; in a text that mixes
// writing directions that is more than what is selected.
//
// Differences from the source:
// - Getting the focus by the tab key selects the whole text on the platforms the source
//   does it on, and so does the source for every way to the focus but a tap. Here a focus
//   an app gives (forceActiveFocus) selects nothing, unless selectAllOnFocus is true.
// - The source reads these platforms from the machine; here they are Theme.platform's,
//   like everything else that differs by platform.
// - The highlight begins where Qt draws the first selected glyph. The original's text
//   engine puts half of the letter spacing before each glyph, Qt all of it after the glyph
//   (engine behaviour, not read): the source's highlight, and its glyphs, stand 0.25 further
//   right for bodyLarge, as every text of this module does against the original.
// - With Theme.StyleControls the field draws the source's handles, toolbar, menu and magnifier of
//   a selection, by the platform as the source does (TextSelectionHandles.qml); the gestures that
//   show them stay the platform's, as in the source. Switching selectionControls takes the style's away at once; the
//   platform's follow from the next focus (editorhints.h). Share is there only with
//   Theme.selectionShare, and is the app's: shareRequested().
// - Not ported: the floating cursor of the keyboard of iOS (a long press on its space bar), which
//   Qt does not report (qiostextresponder.mm); that of a long press is. A triple tap,
//   the toolbar's Look Up, Search Web and Live Text of iOS, the counter of maximumLength,
//   suffixText. A field of more than one line (maxLines) is MultilineTextField.
T.TextField {
    id: control

    // The source's InputDecoration.border, which is an object there: UnderlineInputBorder
    // (input_border.dart:153), the default (input_decorator.dart:2300-2302), or
    // OutlineInputBorder (input_border.dart:331)
    enum Border {
        Underline,
        Outline
    }

    // A label that lies in the place of the text while the field is empty and without
    // focus, and floats above it otherwise
    property string labelText
    // A text below the container
    property string helperText
    // A text below the container in place of the helper text. Not empty: the field shows
    // an error.
    property string errorText
    // Icons at the start and at the end of the container, by their names as Icon takes
    // them
    property string prefixIcon
    property string suffixIcon
    // A text before the input, in its font and the hint's color, that is no part of text: a
    // currency, or an "@" before a name. It shows while the field has the focus or a text; the
    // input begins behind it in any case.
    property alias prefixText: decoration.prefixText
    // input_decorator.dart:3014
    property bool filled: false
    property int border: TextField.Underline
    // Used when filled
    property color fillColor: decoration.defaultFillColor
    // text_field.dart:312
    property real cursorWidth: 2
    // text_field.dart:313, in the middle of the line (flutter: rendering/editable.dart:1835-1862).
    // On iOS and macOS the cursor is 2 higher than this (:2323-2325).
    property real cursorHeight: control.inputLineHeight
    // The color scheme's primary (app.dart:966-967, text_field.dart:1638). A field with an
    // error has the error color whatever is set here (text_field.dart:1235-1238, :1636).
    property color cursorColor: control.Theme.colorScheme.primary
    // text_field.dart:324. true: every focus selects the whole text, but that of a press and the
    // one that comes with the window (flutter: widgets/editable_text.dart:4246-4252,
    // :4963-4970); false: none does. Not set, which is the default (assign undefined to go back):
    // the tab key's does, on macOS, Linux and Windows (:2116-2128).
    property var selectAllOnFocus: undefined
    // What stays free above and below the line when the field brings it into view
    // (text_field.dart:321), see above. It counts from the next time on.
    property real scrollPadding: 20
    // Whether the field brings its line into view. Not in the source: for an app that wants
    // something else to show first. It is read in the frame that would scroll; false stops a
    // scroll that runs, at once, and true scrolls nothing by itself.
    property bool revealEnabled: true
    // Whether the field gives up the focus when something else in the window is pressed, or
    // nothing (editable_text.dart:6880-6910): with a mouse or a stylus, and on Linux, macOS and
    // Windows with a finger too. The source has onTapOutside to change it. For a button that
    // belongs to the field, one that formats its text say, an app sets this to false. The focus
    // goes to the focus scope around the field.
    property bool releaseFocusOnPressOutside: true

    // The height of the line. Not for apps: for a field of the style whose text is not bodyLarge.
    // By itself the line of bodyLarge, 24, and the same multiple for a font size of the app's
    // (generated/typography_defaults_m3.g.dart:135; textleading.h).
    property real inputLineHeight: control.Theme.textTheme.bodyLarge.pixelLineHeightFor(control.font.pixelSize)

    // The label as it is drawn: the scaled box when it has floated
    readonly property Item labelItem: decoration.labelItem
    // The line of the helper text, or of the error text when there is one
    readonly property Item supportingItem: decoration.supportingItem
    // The squares of the icons
    readonly property Item prefixIconItem: decoration.prefixIconItem
    readonly property Item suffixIconItem: decoration.suffixIconItem
    // The line of the text before the input
    readonly property Item prefixItem: decoration.prefixItem
    // The underline, as high as the border is drawn, or the whole outline, which is the
    // container
    readonly property Item indicatorItem: control.border === TextField.Outline ? control.background : container.underlineItem
    // The line the text is edited in: between the paddings, as high as the style's line
    readonly property Item inputItem: inputBox
    // The highlight of the selection, as far as it lies in the input
    readonly property Item selectionItem: selectionBox.visible ? selectionBox : null
    // The drawn handles of a selection with Theme.StyleControls, not turned, while they are
    // there: the collapsed one under the cursor is the start (TextSelectionHandles.qml)
    readonly property Item startHandleItem: handles.startHandleItem
    readonly property Item endHandleItem: handles.endHandleItem
    // The handles of a selection and what the taps and long presses do for them
    // (TextSelectionHandles.qml). Not for apps: the comparison's scenes reach their states through
    // it.
    readonly property alias selectionHandles: handles

    // The Share button of the selection's toolbar was pressed, with the selected text: Qt has no
    // way to share it, so the app does (Theme.selectionShare)
    signal shareRequested(string text)

    // No width of its own, see above
    implicitWidth: Math.max(control.contentWidth, decoration.hintImplicitWidth) + control.leftPadding + control.rightPadding
    implicitHeight: decoration.implicitHeight

    // The input begins after the content padding or the prefix icon and ends before the
    // suffix icon (TextFieldDecoration.qml)
    leftPadding: decoration.mirrored ? decoration.endInset : decoration.startInset
    // In a mirrored layout the text ends before the room the source keeps for the cursor at the
    // right (flutter: rendering/editable.dart:25, :1279, :2279); the hint does not
    rightPadding: decoration.mirrored ? decoration.startInset + control.cursorWidth + 1 : decoration.endInset
    // The template has no line height: the text stands at the top padding, as high as its
    // font. The line of the style is made around it, with the letters in its middle as the
    // source's styles have them (TextLeadingDistribution.even,
    // generated/typography_defaults_m3.g.dart:20).
    topPadding: decoration.inputTop + inputBox.leading
    // The box of the text reaches down to the end of the container, not only to the end of
    // the letters: the template scrolls its text up, and the cursor with it, as soon as the
    // text's line is higher than that box, and its line is rounded up to whole pixels and
    // grows with a glyph from a higher fallback font. The source places the input by its
    // baseline (input_decorator.dart:1163-1170, :1533, :1570), which does not move.
    bottomPadding: decoration.supportingHeight
    // The container ends above the helper or error text
    bottomInset: decoration.supportingHeight

    // generated/text_field_defaults_m3.g.dart:18
    font: control.Theme.textTheme.bodyLarge.font
    // generated/text_field_defaults_m3.g.dart:12-15: the color of bodyLarge, which is
    // onSurface
    color: !control.enabled ? decoration.withOpacity(control.Theme.colorScheme.onSurface, 0.38) : control.Theme.colorScheme.onSurface
    placeholderTextColor: decoration.defaultHintColor
    selectionColor: "transparent"
    selectedTextColor: control.color
    verticalAlignment: TextInput.AlignTop
    // TextAlign.start, by the layout and not by the letters: Qt turns the side round in a
    // mirrored layout
    horizontalAlignment: TextInput.AlignLeft
    // textCapitalization is none by default (text_field.dart:279): the keyboard begins with
    // small letters, where Qt's would begin a sentence with a capital. It corrects and
    // suggests as the source's does (text_field.dart:296, :299).
    inputMethodHints: Qt.ImhNoAutoUppercase

    Accessible.name: decoration.semanticName()
    // The source gives the error text as the field's hint (input_decorator.dart:2756-2758)
    // and the helper text as an element of its own (input_decorator.dart:394-395); here
    // the field has both, one at a time, as it shows them. The hint is no description:
    // the source does not add it there, which would read it twice
    // (input_decorator.dart:2747-2756).
    Accessible.description: control.errorText !== "" ? control.errorText : control.helperText

    // A word that is tapped or held while it is being composed (composedtext.h), and the system's
    // keyboard for passwords (passwordentry.h)
    Component.onCompleted: {
        ComposedText.keepWord(control);
        if (Qt.platform.os === "ios")
            PasswordEntry.watch(control);
    }

    // Unless selectAllOnFocus is set, the whole text is selected when the focus comes by the tab
    // key on macOS, Linux and Windows; on the other platforms the cursor stays where it is, which
    // is the end of a text that was set (flutter 3.41.7:
    // packages/flutter/lib/src/widgets/editable_text.dart:2106-2119, :4776-4794;
    // tools/golden/SCENES.md names the lines of the pinned version).
    onActiveFocusChanged: {
        // only the field with the focus has one
        if (control.activeFocus) {
            inputBox.caretReveal = revealComponent.createObject(control) as CaretReveal;
        } else if (inputBox.caretReveal !== null) {
            // at once, it goes only later: two that follow one input stop each other
            inputBox.caretReveal.input = null;
            inputBox.caretReveal.destroy();
            inputBox.caretReveal = null;
        }
        const withWindow = inputBox.focusCameWithWindow;
        inputBox.focusCameWithWindow = false;
        if (!control.activeFocus)
            return;
        const reason = control.focusReason;
        const platform = control.Theme.platform;
        const byTab = reason === Qt.TabFocusReason || reason === Qt.BacktabFocusReason;
        let selects = byTab && (platform === Theme.MacOS || platform === Theme.Linux || platform === Theme.Windows);
        if (control.selectAllOnFocus === true)
            selects = byTab || (reason !== Qt.MouseFocusReason && !withWindow);
        else if (control.selectAllOnFocus === false)
            selects = false;
        if (selects)
            control.selectAll();
    }

    cursorDelegate: TextFieldCursor {
        // the display text is named, since the input lays its text out again silently
        function placeOf(cursor: rect, text: string): rect {
            return cursor;
        }

        place: placeOf(control.cursorRectangle, control.displayText)
        position: control.cursorPosition
        shown: control.cursorVisible && !control.readOnly && control.selectionStart === control.selectionEnd
        start: control.leftPadding
        cursorWidth: control.cursorWidth
        color: decoration.hasError ? control.Theme.colorScheme.error : control.cursorColor
        lineHeight: inputBox.height
        cursorHeight: control.cursorHeight
        leading: inputBox.leading
        floating: handles.floatingState
        nearFloating: handles.floatingNearCaret
    }

    background: TextFieldContainer {
        id: container

        look: decoration
    }

    // The hover that is shown is a mouse's, never a finger's (HoverSensor.qml)
    HoverSensor {
        id: sensor
    }

    // No selection UI of the platform with the style's controls (editorhints.h)
    EditorHints {
        target: control
        hints: control.Theme.selectionControls === Theme.StyleControls ? Qt.ImhNoEditMenu | Qt.ImhNoTextHandles : 0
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

    TextSelectionHandles {
        id: handles

        input: control
        // the box, without the supporting text below it
        fieldHeight: decoration.containerHeight
        viewport: inputBox
        caretReveal: inputBox.caretReveal
        lineHeight: inputBox.height
        leading: inputBox.leading
        cursorColor: decoration.hasError ? control.Theme.colorScheme.error : control.cursorColor
        cursorWidth: control.cursorWidth

        onShareRequested: text => control.shareRequested(text)
    }

    Component {
        id: revealComponent

        CaretReveal {
            // The source's caret: as high as cursorHeight, on iOS and macOS 2 higher, half of it
            // on either side (TextFieldCursor.qml)
            readonly property real extra: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? 1 : 0

            input: control
            caretRectangle: Qt.rect(control.cursorRectangle.x, inputBox.y + (inputBox.height - control.cursorHeight) / 2 - extra, 1, control.cursorHeight + 2 * extra)
            scrollPadding: control.scrollPadding
            revealEnabled: control.revealEnabled
        }
    }

    Component {
        id: outsideComponent

        PressOutside {
            field: control
            sparesFingers: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.Android || control.Theme.platform === Theme.Fuchsia
        }
    }

    FontMetrics {
        id: metrics

        font: control.font
    }

    TextFieldDecoration {
        id: decoration

        anchors.fill: parent
        labelText: control.labelText
        hintText: control.placeholderText
        helperText: control.helperText
        errorText: control.errorText
        prefixIcon: control.prefixIcon
        suffixIcon: control.suffixIcon
        filled: control.filled
        outlined: control.border === TextField.Outline
        fillColor: control.fillColor
        hintColor: control.placeholderTextColor
        focused: control.activeFocus
        hovered: sensor.hovered
        // text that is being composed is text (the source has it in the field's value)
        empty: control.length === 0 && control.preeditText === ""
        mirrored: control.LayoutMirroring.enabled
        inputFont: control.font
        inputLineHeight: control.inputLineHeight
        inputStart: decoration.mirrored ? control.rightPadding - control.cursorWidth - 1 : control.leftPadding
        inputEnd: decoration.mirrored ? control.leftPadding : control.rightPadding

        // The source's error text is a live region (input_decorator.dart:420-422)
        onErrorTextShown: text => control.Accessible.announce(text, Accessible.Polite)
    }

    // Has no part in what is drawn: the box of the input's line
    Item {
        id: inputBox

        // what the line has above the letters: half of what it is higher than the font
        readonly property real leading: (decoration.inputLineHeight - (metrics.ascent + metrics.descent)) / 2
        // what keeps the line in view while the field has the focus, else null
        property CaretReveal caretReveal: null
        // what watches for a press elsewhere, likewise
        property PressOutside pressOutside: null

        // Whether the field got the focus with its window's. Not told by focusReason, which is
        // Qt.OtherFocusReason for a window on Wayland and Android (qwaylanddisplay.cpp:1041,
        // qandroidplatformwindow.cpp:384), but by the window's content item: it is told of its
        // focus first, the field right after it (qquickdeliveryagent.cpp:486-516, :666-689).
        property bool focusCameWithWindow: false

        Connections {
            target: control.selectAllOnFocus === true ? control.Window.contentItem : null

            function onFocusChanged() {
                inputBox.focusCameWithWindow = control.Window.contentItem.focus && control.activeFocus;
            }
        }

        readonly property bool watched: control.activeFocus && control.releaseFocusOnPressOutside

        onWatchedChanged: {
            if (inputBox.watched) {
                inputBox.pressOutside = outsideComponent.createObject(control) as PressOutside;
            } else if (inputBox.pressOutside !== null) {
                // at once, it goes only later
                inputBox.pressOutside.field = null;
                inputBox.pressOutside.destroy();
                inputBox.pressOutside = null;
            }
        }

        x: control.leftPadding
        y: decoration.inputTop
        width: Math.max(0, control.width - decoration.inputStart - decoration.inputEnd)
        height: decoration.inputLineHeight
        baselineOffset: control.baselineOffset - inputBox.y
    }

    // The highlight of the selection: the primary color at 40 % (app.dart:964-965), behind
    // the text and above the container, only while the field has the focus
    // (text_field.dart:1750-1751)
    Rectangle {
        id: selectionBox

        // What it depends on beyond the two ends of the selection is named, since the
        // template's positions follow the text and how far it is scrolled silently
        readonly property rect box: selectionBox.boxOf(control.selectionStart, control.selectionEnd, control.displayText, control.contentWidth, control.cursorRectangle)

        // The template counts positions from the text's own left edge, moved by what the
        // text is scrolled.
        function boxOf(selectionStart: int, selectionEnd: int, text: string, contentWidth: real, cursor: rect): rect {
            const start = control.positionToRectangle(selectionStart).x;
            const end = control.positionToRectangle(selectionEnd).x;
            const left = Math.max(inputBox.x, control.leftPadding + Math.min(start, end));
            const right = Math.min(inputBox.x + inputBox.width, control.leftPadding + Math.max(start, end));
            // From the top of the letters to the bottom of the line: what the reference
            // measures for the source's default, BoxHeightStyle.includeLineSpacingMiddle
            // (text_field.dart:1769; flutter 3.41.7:
            // packages/flutter/lib/src/widgets/editable_text.dart:2076-2081), on a single
            // line
            return Qt.rect(left, inputBox.y + inputBox.leading, Math.max(0, right - left), inputBox.height - inputBox.leading);
        }

        z: -0.5
        visible: control.activeFocus && control.selectionStart !== control.selectionEnd
        x: selectionBox.box.x
        y: selectionBox.box.y
        width: selectionBox.box.width
        height: selectionBox.box.height
        color: decoration.withOpacity(control.Theme.colorScheme.primary, 0.4)
    }
}
