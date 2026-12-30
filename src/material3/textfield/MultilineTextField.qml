// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its TextField with more than one line (text_field.dart,
// generated/text_field_defaults_m3.g.dart), with the InputDecoration it is given
// (input_decorator.dart), and the Flutter framework 3.47.9 (https://github.com/flutter/flutter):
// the height, the scrolling and the painting of its editable (rendering/editable.dart,
// widgets/editable_text.dart).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// Several lines of plain text to edit, with the decoration TextField has: the source's
// TextField with maxLines, minLines and expands.
//
//     MultilineTextField {
//         width: parent.width
//         labelText: qsTr("Description")
//         maxLines: 4
//     }
//
// It is a type of its own because Qt's input of one line (TextInput) and its input of several
// (TextEdit) are two items. The border, the label and the paddings stand still and only the
// text scrolls, as in the source; a TextArea in a Flickable scrolls its paddings too.
//
// The height. Without one of the app's the field is as high as its text, at least minLines and
// at most maxLines lines, and then the text scrolls. A field that gets a height fills it, which
// is the source's expands:
//
//     MultilineTextField {
//         anchors.fill: parent
//         border: TextField.Outline
//         placeholderText: qsTr("One thought per line")
//     }
//
// The decoration's properties have TextField's names and meanings (TextField.qml); border takes
// TextField.Underline and TextField.Outline. What belongs to the text is at the editor, Qt's
// TextArea: editor.cursorPosition, editor.select(), editor.undo(), editor.textEdited. The most
// used are at the field too: text, length, readOnly, inputMethodHints.
//
// flickable is what scrolls the text, as large as the part of the text that shows. It is a
// plain Flickable, so that an app attaches a ScrollBar to it or gives it to a scroller of its
// own that sets interactive to false and writes contentY. A wheel turns it while it can go on,
// and then the page around; so does a finger, but a drag that began in it on iOS and macOS
// stays with it, as in the source. A text that fits leaves every drag to the page.
//
// Tab and Backtab leave the field, Return and Enter begin a line, and Escape is not taken.
// The focus. The field is a focus scope and the editor has the focus in it, so
// forceActiveFocus() on the field is all an app needs. No way to the focus selects the text:
// the source does that in fields of one line only (flutter: widgets/editable_text.dart:4968).
//
// For assistive technology the editor is the element, with what TextField has as name and
// description; on iOS an item as large as the field stands for it (EditorElement). An app's own Accessible.name or Accessible.description on the field replace
// them there.
//
// The line that is edited stays in view, inside the field at its edges and in the Flickables
// around it with scrollPadding (CaretReveal). The text scrolls in 100 ms when the user types,
// and at once when the cursor moves, also under a mouse that is dragged out of the field; on macOS
// a mouse's drag scrolls only beyond the container's edge, by pixels, as NSTextView's
// (TextSelectionHandles.qml).
//
// The lines are as high as the style's. A TextEdit has no line height: its document has a layout
// of this module (LineLayout, linelayout.h). With it editor.contentWidth is the width the text is
// wrapped at and not that of the longest line.
//
// Parts, for measurement and tests: background is the container, which ends above the helper or
// error text; inputItem is the part of the text that shows, and the others are TextField's.
//
// Differences from the source:
// - A field with a height of its own begins its text at the top. The source has a short text in
//   the middle of an outlined field with expands, unless textAlignVertical is
//   TextAlignVertical.top; that is the only one here.
// - maxLines is 0 where the source has null, no limit. With maxLines 1 the source has another
//   field, which scrolls sideways: that is TextField.
// - The highlight goes by the place of its two ends, as in TextField. In the middle of a text
//   that mixes writing directions that is more than what is selected. Lines that are selected to
//   their end are highlighted as far as the longest line goes, as in the source.
// - A cursor that a program moves in a field with the focus is brought into view like one the
//   user moves; Qt does not tell them apart. Outside the field neither moves anything.
// - After a press held for longer than Application.styleHints.mousePressAndHoldInterval without
//   moving, a drag selects nothing: Qt's TextArea and TextField drop the press then (Qt 6.11.3:
//   qquickpresshandler.cpp:65-82, timerEvent()).
// - A delete key that is held on iOS stops at the begin of a paragraph; another press goes on
//   into the one above. Qt tells iOS the paragraph of the cursor and not the text (Qt 6.11.3:
//   qquicktextcontrol.cpp:1436, qiostextresponder.mm:724), as of every TextEdit.
// - With Theme.StyleControls the handles, the toolbar, the menu and the magnifier of a selection
//   are the source's,
//   as in TextField; an end that is scrolled out of the field has its handle faded out, and a
//   scroll puts the toolbar away until it ends.
// - Not ported: maxLength and its counter, textAlign, textAlignVertical, prefixText, the
//   floating cursor of the keyboard of iOS (TextField.qml).
FocusScope {
    id: root

    // The text, the number of its characters, and whether it can only be read and selected
    property alias text: edit.text
    readonly property alias length: edit.length
    property alias readOnly: edit.readOnly
    // As TextField has them: the keyboard begins with small letters (TextField.qml)
    property alias inputMethodHints: edit.inputMethodHints
    // text_field.dart:300-301. 0: as many as the text has
    property int minLines: 1
    property int maxLines: 0

    // See TextField.qml
    property string labelText
    property string placeholderText
    property string helperText
    property string errorText
    property string prefixIcon
    property string suffixIcon
    property bool filled: false
    property int border: TextField.Underline
    property color fillColor: decoration.defaultFillColor
    property color placeholderTextColor: decoration.defaultHintColor
    // The text's: generated/text_field_defaults_m3.g.dart:12-18
    property font font: root.Theme.textTheme.bodyLarge.font
    property color color: !root.enabled ? decoration.withOpacity(root.Theme.colorScheme.onSurface, 0.38) : root.Theme.colorScheme.onSurface
    property real cursorWidth: 2
    property real cursorHeight: decoration.inputLineHeight
    property color cursorColor: root.Theme.colorScheme.primary
    // What stays free around the line in the pages around the field
    property real scrollPadding: 20
    // Whether the field brings its line into view in the pages around it. Inside the field it
    // does so in any case.
    property bool revealEnabled: true
    property bool releaseFocusOnPressOutside: true

    // Where the text is edited, and what scrolls it
    readonly property T.TextArea editor: edit
    readonly property Flickable flickable: flick

    readonly property Item background: container
    readonly property Item labelItem: decoration.labelItem
    readonly property Item supportingItem: decoration.supportingItem
    readonly property Item prefixIconItem: decoration.prefixIconItem
    readonly property Item suffixIconItem: decoration.suffixIconItem
    readonly property Item indicatorItem: decoration.outlined ? container : container.underlineItem
    readonly property Item inputItem: flick
    // The hint's lines, also while they do not show
    readonly property Item hintItem: decoration.hintItem
    // All of the highlight, also what is scrolled out of view
    readonly property Item selectionItem: watch.selection
    // The drawn handles of a selection, as TextField has them
    readonly property Item startHandleItem: handles.startHandleItem
    readonly property Item endHandleItem: handles.endHandleItem
    // The handles of a selection and what the taps and long presses do for them
    // (TextSelectionHandles.qml). Not for apps: the comparison's scenes reach their states through
    // it.
    readonly property alias selectionHandles: handles

    // The Share button of the selection's toolbar was pressed, with the selected text: Qt has no
    // way to share it, so the app does (Theme.selectionShare)
    signal shareRequested(string text)

    // No width of its own, as TextField: the hint's
    implicitWidth: decoration.hintImplicitWidth + decoration.startInset + decoration.endInset
    implicitHeight: decoration.implicitHeight
    // of the first line, as TextField has it
    baselineOffset: flick.y + flick.baselineOffset

    // The field itself is no element: the editor has its name and description
    Accessible.ignored: true
    Accessible.name: decoration.semanticName()
    // the error text, else the helper text, as TextField
    Accessible.description: root.errorText !== "" ? root.errorText : root.helperText

    TextFieldContainer {
        id: container

        width: root.width
        height: decoration.containerHeight
        look: decoration
    }

    // A press beside the text, on the paddings, the label or an icon, is one in the text: the
    // source's field listens for them as a whole (text_field.dart:1892-1895). A finger's counts
    // when it is lifted, so that the page can be scrolled here.
    MouseArea {
        id: beside

        property bool selects: false

        function cursorTo(x: real, y: real, extend: bool) {
            const place = beside.mapToItem(edit, x, y);
            const position = edit.positionAt(place.x, place.y);
            if (extend)
                edit.moveCursorSelection(position);
            else
                edit.cursorPosition = position;
        }

        anchors.fill: parent
        cursorShape: Qt.IBeamCursor
        preventStealing: beside.selects

        onPressed: mouse => {
            beside.selects = mouse.source === Qt.MouseEventNotSynthesized;
            if (!beside.selects)
                return;
            root.forceActiveFocus(Qt.MouseFocusReason);
            beside.cursorTo(mouse.x, mouse.y, mouse.modifiers & Qt.ShiftModifier);
        }
        onPositionChanged: mouse => {
            if (beside.selects)
                beside.cursorTo(mouse.x, mouse.y, true);
        }
        onClicked: mouse => {
            if (beside.selects)
                return;
            root.forceActiveFocus(Qt.MouseFocusReason);
            beside.cursorTo(mouse.x, mouse.y, false);
            // a keyboard that was put away comes back, as Qt's TextEdit has it
            if (!root.readOnly)
                InputMethod.show();
        }
    }

    // The hover that is shown is a mouse's, never a finger's (HoverSensor.qml)
    HoverSensor {
        id: sensor
    }

    FontMetrics {
        id: metrics

        font: root.font
    }

    TextFieldDecoration {
        id: decoration

        // What the field has besides the input (input_decorator.dart:1080-1086)
        readonly property real inputInsets: decoration.contentPaddingTop + decoration.topHeight + decoration.contentPaddingBottom + decoration.densityOffset
        // The lines of the text that show without a height of the app's (flutter:
        // rendering/editable.dart:2416-2424)
        readonly property int lineCount: Math.max(root.minLines, root.maxLines > 0 ? Math.min(lines.lineCount, root.maxLines) : lines.lineCount)

        anchors.fill: parent
        labelText: root.labelText
        hintText: root.placeholderText
        helperText: root.helperText
        errorText: root.errorText
        prefixIcon: root.prefixIcon
        suffixIcon: root.suffixIcon
        filled: root.filled
        outlined: root.border === TextField.Outline
        fillColor: root.fillColor
        hintColor: root.placeholderTextColor
        focused: root.activeFocus
        hovered: sensor.hovered
        // text that is being composed is text (the source has it in the field's value)
        empty: edit.length === 0 && edit.preeditText === ""
        mirrored: root.LayoutMirroring.enabled
        inputFont: root.font
        inputLineHeight: root.Theme.textTheme.bodyLarge.pixelLineHeightFor(root.font.pixelSize)
        // the input, and the hint also while there is a text: the source keeps its room
        // (maintainHintSize, input_decorator.dart:1099-1103)
        inputHeight: Math.max(decoration.lineCount * decoration.inputLineHeight, root.placeholderText !== "" ? decoration.hintHeight : 0)
        // Underline: as in TextField, but a field that is higher than its lines begins at the
        // top of its content padding (input_decorator.dart:1137-1149 with expands). Outline:
        // in the middle between the outline's edges, and not below its content padding
        // (input_decorator.dart:1177-1197 with TextAlignVertical.top, :1222-1236).
        inputTop: {
            const top = decoration.contentPaddingTop + decoration.topHeight + decoration.densityOffset / 2;
            if (decoration.outlined)
                return Math.min((decoration.containerHeight - flick.shownHeight) / 2, top);
            return decoration.containerHeight > decoration.implicitContainerHeight + 0.01 ? top : top + decoration.interactiveAdjustment;
        }
        // as many lines as the field may have (text_field.dart:1248-1249)
        hintWrapMode: Text.Wrap
        hintMaximumLineCount: root.maxLines > 0 ? root.maxLines : 2147483647

        // the element for assistive technology is the editor
        onErrorTextShown: text => edit.Accessible.announce(text, Accessible.Polite)
    }

    Flickable {
        id: flick

        // The input and the hint, as much of them as the container has room for
        // (input_decorator.dart:1080-1103)
        readonly property real shownHeight: Math.max(0, Math.min(decoration.inputHeight, decoration.containerHeight - decoration.inputInsets))

        x: decoration.mirrored ? decoration.endInset : decoration.startInset
        y: decoration.inputTop
        width: Math.max(0, root.width - decoration.startInset - decoration.endInset)
        height: flick.shownHeight
        // the letters are in the middle of their line (linelayout.h)
        baselineOffset: (decoration.inputLineHeight + metrics.ascent - metrics.descent) / 2
        contentWidth: flick.width
        contentHeight: lines.lineCount * decoration.inputLineHeight
        // only a text that scrolls is cut off at the edges (flutter: rendering/editable.dart:
        // 2683): the cursor reaches out of its line
        clip: flick.contentHeight > flick.height
        // a drag is the page's when there is nothing to scroll
        flickableDirection: Flickable.AutoFlickIfNeeded
        // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere (flutter:
        // widgets/scroll_configuration.dart:243-257)
        boundsBehavior: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds

        T.TextArea {
            id: edit

            // The line the cursor is in, and what the letters are below its top. As for
            // TextField's cursor the rectangle is followed by its value.
            readonly property real cursorLineTop: lines.lineAt(edit.cursorRectangle) * decoration.inputLineHeight

            function leave(forward: bool) {
                const next = edit.nextItemInFocusChain(forward);
                if (next)
                    next.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason);
            }

            // Page Up and Page Down, which Qt's TextArea has not: the cursor goes as far as the
            // field shows (flutter: widgets/default_text_editing_shortcuts.dart:267-291,
            // widgets/editable_text.dart:6752-6764); on iOS and macOS the text scrolls by 0.8 of
            // that and the cursor stays, unless Shift is held (:695-715, :5588-5616; widgets/
            // scrollable_helpers.dart:446)
            function page(forward: bool, extend: bool): bool {
                const way = (forward ? 1 : -1) * flick.height;
                const cupertino = root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS;
                if (cupertino && !extend) {
                    flick.contentY = Math.max(0, Math.min(flick.contentY + 0.8 * way, flick.contentHeight - flick.height));
                    return true;
                }
                const place = edit.cursorRectangle;
                const y = place.y + place.height / 2 + way;
                const position = y < 0 ? 0 : y > flick.contentHeight ? edit.length : edit.positionAt(place.x, y);
                if (extend)
                    edit.moveCursorSelection(position);
                else
                    edit.cursorPosition = position;
                return true;
            }

            focus: true
            width: flick.width
            height: Math.max(flick.height, flick.contentHeight)
            font: root.font
            color: root.color
            // the field draws the highlight
            selectionColor: "transparent"
            selectedTextColor: root.color
            textFormat: TextEdit.PlainText
            wrapMode: TextEdit.Wrap
            // TextAlign.start, by the layout and not by the letters. Qt turns the side round
            // itself where the text inherits the mirroring.
            horizontalAlignment: decoration.mirrored && !edit.LayoutMirroring.enabled ? TextEdit.AlignRight : TextEdit.AlignLeft
            // the room the source keeps for the cursor at the end of a line (flutter:
            // rendering/editable.dart:25, :1279, :2279)
            rightPadding: root.cursorWidth + 1
            // text_field.dart:279, see TextField.qml
            inputMethodHints: Qt.ImhNoAutoUppercase

            Accessible.ignored: lines.hasElement
            Accessible.name: root.Accessible.name
            Accessible.description: root.Accessible.description
            Accessible.multiLine: true

            // a word that is tapped or held while it is being composed (composedtext.h)
            Component.onCompleted: ComposedText.keepWord(edit)

            // Qt's TextArea would write a tab character. Backtab is nothing to it and goes on by
            // itself.
            Keys.priority: Keys.BeforeItem
            Keys.onTabPressed: event => {
                event.accepted = !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier));
                if (event.accepted)
                    edit.leave(!(event.modifiers & Qt.ShiftModifier));
            }
            Keys.onPressed: event => {
                event.accepted = (event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown) && !(event.modifiers & ~(Qt.ShiftModifier | Qt.KeypadModifier)) && edit.page(event.key === Qt.Key_PageDown, event.modifiers & Qt.ShiftModifier);
            }

            cursorDelegate: TextFieldCursor {
                place: edit.cursorRectangle
                position: edit.cursorPosition
                shown: edit.cursorVisible && !edit.readOnly && edit.selectionStart === edit.selectionEnd
                cursorWidth: root.cursorWidth
                color: decoration.hasError ? root.Theme.colorScheme.error : root.cursorColor
                lineHeight: decoration.inputLineHeight
                cursorHeight: root.cursorHeight
                leading: edit.cursorRectangle.y - edit.cursorLineTop
                floating: handles.floatingState
                nearFloating: handles.floatingNearCaret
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
        }
    }

    EditorLines {
        id: lines

        lineHeight: root.Theme.textTheme.bodyLarge.lineHeight
        // the line of bodyLarge's font at a text scale (decision 0026), as inputLineHeight
        textStyle: root.Theme.textTheme.bodyLarge
        editor: edit

        onCursorMoved: {
            // not while a finger of iOS drags the selection (TextSelectionHandles.qml)
            if (!handles.keepsViewport)
                watch.caretReveal?.showCaret();
        }
    }

    // No selection UI of the platform with the style's controls (editorhints.h)
    EditorHints {
        target: edit
        hints: root.Theme.selectionControls === Theme.StyleControls ? Qt.ImhNoEditMenu | Qt.ImhNoTextHandles : 0
    }

    TextSelectionHandles {
        id: handles

        area: edit
        lines: lines
        viewport: flick
        outline: container
        caretReveal: watch.caretReveal
        lineHeight: decoration.inputLineHeight
        leading: (decoration.inputLineHeight - (metrics.ascent + metrics.descent)) / 2
        cursorColor: decoration.hasError ? root.Theme.colorScheme.error : root.cursorColor
        cursorWidth: root.cursorWidth

        onShareRequested: text => root.shareRequested(text)
    }

    Loader {
        anchors.fill: parent
        active: lines.hasElement
        sourceComponent: EditorElement {
            Accessible.role: Accessible.EditableText
            editor: edit
        }
    }

    // What there is only while the field has the focus
    QtObject {
        id: watch

        property CaretReveal caretReveal: null
        property PressOutside pressOutside: null
        property Item selection: null

        readonly property bool focused: root.activeFocus
        readonly property bool watched: root.activeFocus && root.releaseFocusOnPressOutside
        // only a field with the focus shows its selection (text_field.dart:1750-1751)
        readonly property bool selected: root.activeFocus && edit.selectionStart !== edit.selectionEnd

        onFocusedChanged: {
            if (watch.focused) {
                watch.caretReveal = revealComponent.createObject(root) as CaretReveal;
            } else if (watch.caretReveal !== null) {
                // at once, it goes only later: two that follow one input stop each other
                watch.caretReveal.input = null;
                watch.caretReveal.destroy();
                watch.caretReveal = null;
            }
        }

        onWatchedChanged: {
            if (watch.watched) {
                watch.pressOutside = outsideComponent.createObject(root) as PressOutside;
            } else if (watch.pressOutside !== null) {
                // at once, it goes only later
                watch.pressOutside.field = null;
                watch.pressOutside.destroy();
                watch.pressOutside = null;
            }
        }

        onSelectedChanged: {
            if (watch.selected) {
                watch.selection = selectionComponent.createObject(edit) as Item;
            } else if (watch.selection !== null) {
                watch.selection.visible = false;
                watch.selection.destroy();
                watch.selection = null;
            }
        }
    }

    Component {
        id: revealComponent

        CaretReveal {
            // The source's caret, see TextField.qml, but not less than the line (flutter:
            // widgets/editable_text.dart:4071-4078)
            readonly property real extra: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS ? 1 : 0
            readonly property real caretHeight: Math.max(root.cursorHeight + 2 * extra, decoration.inputLineHeight)

            input: edit
            viewport: flick
            caretRectangle: Qt.rect(edit.cursorRectangle.x, edit.cursorLineTop + (decoration.inputLineHeight - caretHeight) / 2, 1, caretHeight)
            scrollPadding: root.scrollPadding
            revealEnabled: root.revealEnabled
        }
    }

    Component {
        id: outsideComponent

        PressOutside {
            field: root
            sparesFingers: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.Android || root.Theme.platform === Theme.Fuchsia
        }
    }

    // The highlight: the primary color at 40 % (app.dart:964-965), behind the text. Three boxes:
    // what is selected of the first line, the lines between, and what is selected of the last
    // one. A line that is selected beyond its end is highlighted as far as the longest line goes
    // (BoxWidthStyle.max, flutter: widgets/editable_text.dart:2097-2110; Skia's TextLine.cpp:
    // 1405-1424). Upwards and downwards the boxes of two lines meet in the middle of what is
    // free between their letters, and the last line of the text ends with its line
    // (BoxHeightStyle.includeLineSpacingMiddle, flutter: widgets/editable_text.dart:2085-2090;
    // Skia's TextLine.cpp:1278-1290).
    Component {
        id: selectionComponent

        Item {
            id: selection

            readonly property color highlight: decoration.withOpacity(root.Theme.colorScheme.primary, 0.4)
            readonly property real lineHeight: decoration.inputLineHeight
            readonly property real leading: (decoration.inputLineHeight - (metrics.ascent + metrics.descent)) / 2
            // What the places depend on beyond the two positions is named: they follow the text
            // silently, and the side the lines are at only the cursor tells once they are there
            readonly property rect startPlace: selection.placeOf(edit.selectionStart, edit.text, edit.width, lines.lineCount, edit.cursorRectangle)
            readonly property rect endPlace: selection.placeOf(edit.selectionEnd, edit.text, edit.width, lines.lineCount, edit.cursorRectangle)
            readonly property int firstLine: lines.lineAt(selection.startPlace)
            readonly property int lastLine: lines.lineAt(selection.endPlace)
            // The lines are at the start of the layout, and are read from where their letters begin
            readonly property bool atTheRight: edit.effectiveHorizontalAlignment === TextEdit.AlignRight
            readonly property bool rightToLeft: selection.directionOf(edit.text)
            readonly property real longest: selection.longestLine(edit.text, edit.width, lines.lineCount)
            readonly property real lineLeft: selection.atTheRight && !selection.rightToLeft ? edit.width - edit.rightPadding - selection.longest : 0
            readonly property real lineRight: selection.atTheRight ? edit.width - edit.rightPadding : Math.max(selection.longest, selection.startPlace.x)
            readonly property real lineStart: selection.rightToLeft ? selection.lineRight : selection.lineLeft
            readonly property real lineEnd: selection.rightToLeft ? selection.lineLeft : selection.lineRight
            // Latin lines at the right begin each at a place of its own, and the last one's
            // highlight does so too
            readonly property real lastStart: selection.atTheRight && !selection.rightToLeft ? selection.startOfLine(selection.endPlace, selection.lineLeft) : selection.lineStart
            readonly property bool oneLine: selection.firstLine === selection.lastLine
            readonly property real firstTop: selection.firstLine * selection.lineHeight + (selection.firstLine === 0 ? selection.leading : selection.leading / 2)
            readonly property real lastBottom: (selection.lastLine + 1) * selection.lineHeight + (selection.lastLine === lines.lineCount - 1 ? 0 : selection.leading / 2)
            // Where the box of the first line ends and that of the last one begins, from firstTop
            readonly property real firstBottom: (selection.firstLine + 1) * selection.lineHeight + selection.leading / 2 - selection.firstTop
            readonly property real lastTop: selection.lastLine * selection.lineHeight + selection.leading / 2 - selection.firstTop

            function directionOf(text: string): bool {
                return lines.rightToLeft();
            }

            function startOfLine(place: rect, left: real): real {
                return edit.positionToRectangle(edit.positionAt(left, place.y + place.height / 2)).x;
            }

            function longestLine(text: string, width: real, lineCount: int): real {
                return lines.longestLine();
            }

            function placeOf(position: int, text: string, width: real, lineCount: int, cursor: rect): rect {
                return edit.positionToRectangle(position);
            }

            z: -0.5
            x: selection.oneLine ? Math.min(selection.startPlace.x, selection.endPlace.x) : Math.min(selection.lineStart, selection.lineEnd)
            y: selection.firstTop
            width: selection.oneLine ? Math.abs(selection.endPlace.x - selection.startPlace.x) : Math.abs(selection.lineEnd - selection.lineStart)
            height: selection.lastBottom - selection.firstTop

            Rectangle {
                readonly property real end: selection.oneLine ? selection.endPlace.x : selection.lineEnd

                x: Math.min(selection.startPlace.x, end) - selection.x
                width: Math.abs(end - selection.startPlace.x)
                height: selection.oneLine ? selection.height : selection.firstBottom
                color: selection.highlight
            }

            Rectangle {
                visible: selection.lastLine - selection.firstLine > 1
                x: Math.min(selection.lineStart, selection.lineEnd) - selection.x
                y: selection.firstBottom
                width: Math.abs(selection.lineEnd - selection.lineStart)
                height: selection.lastTop - selection.firstBottom
                color: selection.highlight
            }

            Rectangle {
                visible: !selection.oneLine
                x: Math.min(selection.lastStart, selection.endPlace.x) - selection.x
                y: selection.lastTop
                width: Math.abs(selection.endPlace.x - selection.lastStart)
                height: selection.height - selection.lastTop
                color: selection.highlight
            }
        }
    }
}
