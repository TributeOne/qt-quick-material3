// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): when its TextField and SelectableText show the handles of
// a selection (text_field.dart, selectable_text.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the gestures of a text and the drags of its handles
// (widgets/text_selection.dart), where the handles stand (rendering/editable.dart), when the
// toolbar shows, its buttons and what they do (widgets/editable_text.dart), and where it stands
// (widgets/text_selection_toolbar_anchors.dart); when the magnifier shows (widgets/text_selection.dart,
// material_ui's magnifier.dart). On iOS from Flutter's Cupertino library (the package
// cupertino_ui 1.1.8, https://github.com/flutter/packages): which of its parts show there, and
// their labels (localizations.dart).
// Copyright 2013 The Flutter Authors (material_ui, cupertino_ui), Copyright 2014 The Flutter
// Authors (the framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The handles and the toolbar of a selection with Theme.StyleControls: the inside of TextField,
// MultilineTextField and SelectableText, and not for apps. The control hands its taps and long
// presses of a finger or a stylus here (tapped(), longPressed()), and its secondary clicks
// (secondaryClicked()), and tells where its text is. The toolbar is below, after the handles.
//
// Short references below: widgets/text_selection.dart and rendering/editable.dart of the
// framework, text_field.dart and selectable_text.dart of material_ui.
//
// Which. On iOS the parts of cupertino_ui, as in the source (cupertinoTextSelectionHandleControls,
// material_ui's text_field.dart:1630-1650; decision 0024): its handles (TextSelectionHandle with
// cupertino), its magnifier (CupertinoTextMagnifier) and its toolbar
// (CupertinoTextSelectionToolbar), or the system's loupe and edit menu where a tool shows them
// (Theme.selectionLoupe, Theme.selectionMenu, below). Elsewhere the Material ones (decision 0023).
//
// When. The handles only on Android, Fuchsia and iOS, the platforms with handles in the source;
// the gestures below on every platform, Linux, macOS
// and Windows too, where they select and show the toolbar without handles. Only for a finger or a
// stylus, which is what the control's handler takes (text_selection.dart:2481-2483). The handles
// show after a tap, a
// double tap, a long press and a drag of a handle (text_field.dart:1418-1444,
// selectable_text.dart:651-672): a collapsed one under the cursor where the text can be edited
// and is not empty, two where a part is selected. Every other change of the text, the cursor or
// the selection takes them away: the source does so for the keyboard's (cause keyboard), and
// keeps them for an app's, which Qt does not tell apart. So do the loss of the focus and a
// disabled field. An end that is out of the text's visible part has its handle faded out
// (editable.dart:697-728).
//
// The gestures are the source's of the platform (Theme.platform), as are the handles' drags:
// - Android and Fuchsia: a tap leaves the cursor where Qt puts it, at the place of the tap
//   (text_selection.dart:2633-2648); a double tap and a long press select the word
//   (:2953-2960, :2782-2789). A handle does not go past the other end (:845-847, :990-992).
// - Linux and Windows: the same, the tap's cursor set at its press there (:2526-2533).
// - macOS: a tap as on Linux (:2510-2525), a long press as on iOS (:2752-2781).
// - iOS: a tap puts the cursor at the nearer edge of the word, and keeps a selection it is in
//   and a cursor it is on (:2649-2722); a long press in a field with the focus that can be edited
//   puts the cursor at the press, else it selects the word (:2752-2781). A handle that is dragged
//   past the other end becomes that end (:806-829, :951-966).
//
// Where. In the window's overlay, as the source puts them in its Overlay so that nothing that
// clips cuts them (text_selection.dart:1605-1633), above everything else in it. In a popup that
// is open they go into the popup's item instead: the overlay filters the presses of its items
// for each popup that is open, and one on an item that is not in the popup counts as outside it,
// which closes a popup or is kept from what lies there by a modal one (Qt 6.11.3:
// qquickoverlay.cpp:562-579, childMouseEventFilter()). Their color is the field's, not the
// overlay's: there is no TextSelectionTheme in this style, so it is primary (material_ui's
// text_selection.dart:82-83).
//
// Words are Qt's (selectWord()): a word ends at white space and at Qt's separators, punctuation
// among them, where the source asks ICU, which keeps "don't" and "example.com" one word. A press
// on white space selects the word before it in Qt.
//
// A long press goes on into a drag (onSingleLongTapMoveUpdate, text_selection.dart:2808-2860):
// every move of its finger, however far, selects the words from the one pressed first to the one
// under the finger (editable.dart:2158-2184), and on iOS and macOS in a field with the focus that
// can be edited moves the cursor instead. The finger is the long press's then: no Flickable around
// takes it (LongPressDrag, longpressdrag.h). On iOS the cursor that moves floats with the finger
// (floatingCursorItem, below).
//
// The magnifier shows while a handle is dragged (text_selection.dart:747-753, :917-923,
// :1019-1041) and while a long press is held (:2792, :2859, :2962-2966), on Android
// (TextMagnifier.qml) and on iOS; not on Fuchsia, which has no magnifier in the source
// (material_ui's magnifier.dart:52-62, text_selection.dart:2237-2247). It takes the toolbar away
// when it comes (:1174-1181). On Android it lies in the window's overlay below the handles,
// which it does not show (shouldDisplayHandlesInMagnifier, magnifier.dart:45;
// text_selection.dart:1199-1203), also for a text in a popup, where the handles are in the
// popup's item and so under it and in its picture; it hides itself there while the finger is
// too far past an end of the line, and is the magnifier still, the toolbar staying away
// (material_ui's magnifier.dart:185-207). On iOS a tool's loupe takes the finger
// where there is one (Theme.selectionLoupe: begin() with the editor, move() with every move,
// end(), the finger and the caret in the editor's coordinates), else CupertinoTextMagnifier
// above the overlay, which shows the handles.
QtObject {
    id: root

    // The text: one of the two, by its kind
    property T.TextField input: null
    property T.TextArea area: null
    // What a TextArea's lines are (null for input)
    property EditorLines lines: null
    // The part of the field the text shows in. Points are counted from its corner.
    property Item viewport: null
    // The visible edge of a field of several lines, around the viewport and its padding: a
    // mouse's drag on macOS scrolls beyond it (autoScrollStep()); null for the viewport's
    property Item outline: null
    // The height of a line, and what it has above its letters
    property real lineHeight: 0
    property real leading: 0
    // Whether a cursor has a handle: in a text to edit, not in a SelectableText
    // (selectable_text.dart:656-658)
    property bool collapsedHandle: true

    // The handles while they are there, for measurement and tests: the drawn handle, not turned.
    // The collapsed one is the start.
    readonly property Item startHandleItem: root.startHandle?.handleItem ?? null
    readonly property Item endHandleItem: root.endHandle?.handleItem ?? null

    // What the gestures of the control are for: the style's controls, on every platform
    readonly property Item editor: root.input ?? root.area
    readonly property bool styleControls: root.editor !== null && root.editor.enabled && root.editor.Theme.selectionControls === Theme.StyleControls
    readonly property bool gestures: root.styleControls
    // The platforms with handles, Android, Fuchsia and iOS (text_field.dart:1668-1673): the
    // desktopTextSelectionHandleControls of Linux and Windows, which macOS takes here, draw none
    // (decision 0023)
    readonly property bool touchPlatform: {
        const platform = root.editor?.Theme.platform ?? Theme.Android;
        return platform === Theme.Android || platform === Theme.Fuchsia || platform === Theme.IOS;
    }
    // The platforms whose toolbar is the one of a finger, Android and iOS; the others have the
    // pointer's menu, Fuchsia with the buttons of a finger in it
    // (adaptive_text_selection_toolbar.dart:258-339)
    readonly property bool touchToolbar: {
        const platform = root.editor?.Theme.platform ?? Theme.Android;
        return platform === Theme.Android || platform === Theme.IOS;
    }

    // The Material parts on every platform (Theme.selectionLook): the look of the parts only,
    // what a touch or a mouse does on the text follows the platform
    readonly property bool materialLook: (root.editor?.Theme.selectionLook ?? Theme.PlatformLook) === Theme.MaterialLook
    // What a finger does on the text and how the text scrolls meanwhile, on iOS (decision 0024),
    // whatever the parts look like
    readonly property bool iosTouch: (root.editor?.Theme.platform ?? Theme.Android) === Theme.IOS
    // cupertino_ui's parts, on iOS (decision 0024): their drawing, the handles' hit area and
    // drag, the toolbar and its labels, the magnifier, the system's menu and loupe
    readonly property bool cupertino: root.iosTouch && !root.materialLook

    // Sharing the selected text, which Qt cannot do: the control hands it on with its own signal
    signal shareRequested(string text)

    // The source's _showSelectionHandles
    property bool showing: false
    // A change of ours is going on: what changes meanwhile does not take the handles away, and
    // they stay where they are until it is done
    property bool steering: false

    // State of a drag (text_selection.dart:698-716): the finger's y at the handle's place, and
    // from there to the middle of the line, in the scene; the selection when it began
    property real dragPosition: 0
    property real dragTarget: 0
    property int dragStartStart: 0
    property int dragStartEnd: 0
    // The handle that is dragged: 0 none, 1 the start, 2 the end
    property int dragging: 0

    // State of a tap until Qt has done with its release
    property int tapCount: 0
    property point tapPosition
    property int tapSelectionStart: 0
    property int tapSelectionEnd: 0
    property bool tapFocused: false

    // What a long press selected, until the finger is up
    property bool holding: false
    property int heldStart: 0
    property int heldEnd: 0
    // Where the long press was, and whether its moves select words, else they move the cursor
    property int heldOrigin: 0
    property bool heldWords: true
    // Whether the editor had the focus when the long press began
    property bool heldFocused: false

    // The floating cursor of a long press on iOS in a field with the focus that can be edited
    // (text_selection.dart:2763-2780, :2835-2845, :2967-2974; flutter: widgets/editable_text.dart:
    // 3795-3908; rendering/editable.dart:2463-2564, :3027-3088), shown when and where the native
    // one is (floatOnLines(), decision 0024): from the first change of line on, at the finger's
    // x and on the line it snaps to; the cursor goes to the place on that line. The source's
    // stands half of a line above the finger from the press on, kept within the text and 4
    // around it, 5 below (floatingCursorAddedMargin, editable.dart:326, :2463-2525). It is the
    // caret of iOS (the field's width, the line and 2 more, editable.dart:2325), grown by 0.5
    // to the sides and 1 above and below (:28-33), with corners of 1 (:36), in the cursor's
    // color at 0.75 (:3078), on iOS at 1 (native), above the text. Meanwhile
    // the cursor itself stops blinking and is drawn in CupertinoColors.inactiveGray, and not at
    // all where its middle is less than 15 from the floating one's (:38-43, :3027-3051); the
    // cursor of a TextField is the field's cursorDelegate (TextFieldCursor.qml). At the release
    // it goes to the cursor's place in 150 ms (native; the source's 125 ms), decelerating
    // (editable_text.dart:2619, :3846-3908), shrinking to the caret, with the cursor not drawn;
    // then it is gone. The source starts it on macOS too and ends it on iOS only (:2967-2974);
    // here macOS has none.
    // 0: none, 1: it floats with the finger, 2: it goes back to the cursor
    property int floatingState: 0
    // The corner of its caret before it grows, in the viewport; and its way back
    property point floatingOffset
    property point floatingFrom
    property point floatingTo
    property real floatingBack: 0
    // The color and the width of the field's cursor; a SelectableText, which has none, the
    // primary
    property color cursorColor: root.color
    property real cursorWidth: 2
    property Item floatingCursorItem: null
    // Whether the cursor is drawn: not while the floating one is near or on its way back
    readonly property bool floatingNearCaret: root.floatingState === 1 && root.floatingDistance(root.floatingOffset, root.input?.cursorPosition ?? root.area?.cursorPosition ?? 0, root.moved) < 15

    // The finger of the long press, while it holds it
    readonly property LongPressDrag longPressDrag: LongPressDrag {
        editor: root.editor

        onMoved: position => root.longPressMoved(position)
        onOtherTapped: root.otherFingerTapped()
        onEnded: root.released()
    }
    readonly property bool longPressHeld: root.longPressDrag.holding

    // The mouse on macOS (mouseselection.h): Qt's editor selects by itself; Shift goes on from
    // the anchor, a drag from a double click goes word by word, and a drag scrolls at the edge
    readonly property MouseSelection mouseSelection: MouseSelection {
        editor: root.editor
        enabled: root.styleControls && root.macDesktop

        onShiftPressed: (position, start, end, cursor, focused) => root.shiftPressed(position, start, end, cursor, focused)
        onDragged: scenePosition => root.trackAutoScroll(4, scenePosition)
        onDragEnded: root.autoScrollDirection = 0
    }

    // A press with Shift on macOS selects from the selection's anchor to the press, also to the
    // other side of it, from a double click's word its start; from the start of the text in a
    // field without the focus (native, measured on macOS against NSTextField). The source
    // expands from the end that is farther from the press (text_selection.dart:2311-2331,
    // :2508-2518). Qt has extended it from its anchor meanwhile; this follows after.
    property var shiftPress: null

    function shiftPressed(position: point, start: int, end: int, cursor: int, focused: bool) {
        root.shiftPress = {
            "position": position,
            "anchor": focused ? (cursor === start ? end : start) : 0
        };
        Qt.callLater(root.expandSelection);
    }

    function expandSelection() {
        const press = root.shiftPress;
        root.shiftPress = null;
        if (!press || !root.editor)
            return;
        root.selectRange(press.anchor, root.positionAt(press.position.x, press.position.y));
    }

    // What is shown, from the state after a change of ours
    readonly property bool collapsed: root.input ? root.input.selectionStart === root.input.selectionEnd : root.area ? root.area.selectionStart === root.area.selectionEnd : true
    readonly property bool readOnly: root.input?.readOnly ?? root.area?.readOnly ?? true
    readonly property bool focused: root.editor?.activeFocus ?? false
    // Which handles there are, also kept while a change of ours is going on: a handle that is
    // dragged stays, and one that is there does not fade in again
    property bool startShown: false
    property bool endShown: false
    readonly property Binding startShownBinding: Binding {
        target: root
        property: "startShown"
        // a selection that a drag of the end handle has made empty has that handle only
        // (text_selection.dart:1781-1786)
        value: root.gestures && root.touchPlatform && root.focused && (root.dragging === 1 || (root.showing && (!root.collapsed || (root.dragging !== 2 && root.collapsedHandle && !root.readOnly))))
        when: !root.steering
        restoreMode: Binding.RestoreNone
    }
    readonly property Binding endShownBinding: Binding {
        target: root
        property: "endShown"
        // the handle that is dragged stays, also over an empty selection (:1809-1818)
        value: root.gestures && root.touchPlatform && root.focused && (root.dragging === 2 || (root.showing && !root.collapsed))
        when: !root.steering
        restoreMode: Binding.RestoreNone
    }

    // The places of the handles, kept while a change of ours is going on. Asked for only while a
    // handle shows: a Binding evaluates its value also while it is off, and a TextEdit that is
    // asked for a place before it is complete drops the text it was declared with.
    property rect startPlace
    property rect endPlace
    readonly property Binding startBinding: Binding {
        target: root
        property: "startPlace"
        value: !root.startShown ? root.startPlace : root.placeOf(root.input?.selectionStart ?? root.area?.selectionStart ?? 0, !root.collapsed, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0))
        when: !root.steering && root.startShown
        restoreMode: Binding.RestoreNone
    }
    readonly property Binding endBinding: Binding {
        target: root
        property: "endPlace"
        value: !root.endShown ? root.endPlace : root.placeOf(root.input?.selectionEnd ?? root.area?.selectionEnd ?? 0, true, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0))
        when: !root.steering && root.endShown
        restoreMode: Binding.RestoreNone
    }

    // Read for the bindings: mapToItem() does not tell when an item in between moves or scrolls.
    // Worked out only while a handle, the floating cursor or a toolbar of ours shows: an item
    // above the text that is being deleted moves the items below it (a page that hides its
    // header), and the items in between are no longer there to be read.
    readonly property real moved: {
        if (!root.styleControls || !(root.startShown || root.endShown || root.floatingState !== 0 || root.toolbarWanted || root.toolbar !== null))
            return 0;
        let sum = 0;
        if (root.viewport)
            sum += root.viewport.x + root.viewport.y + root.viewport.width + root.viewport.height;
        for (let item = root.editor; item; item = item.parent)
            sum += item.x + item.y;
        return sum;
    }

    property TextSelectionHandle startHandle: null
    property TextSelectionHandle endHandle: null

    onStartShownChanged: {
        if (!root.startShown)
            root.handleGone(1);
        root.startHandle = root.renew(root.startHandle, root.startShown, true);
    }
    onEndShownChanged: {
        if (!root.endShown)
            root.handleGone(2);
        root.endHandle = root.renew(root.endHandle, root.endShown, false);
    }

    // A handle that goes while it is dragged, with the focus or the field's enabled, takes its
    // drag with it: no release of its finger comes to it then
    function handleGone(handle: int) {
        if (root.dragging !== handle)
            return;
        root.dragging = 0;
        root.handleDragged = false;
        root.hideMagnifier();
    }

    // The window's overlay, or the item of the open popup the text is in
    function host(): Item {
        const overlay = root.editor.T.Overlay.overlay;
        for (let item = root.editor; item; item = item.parent) {
            if (item.parent === overlay)
                return item;
        }
        return overlay;
    }

    function renew(handle: TextSelectionHandle, wanted: bool, start: bool): TextSelectionHandle {
        if (handle !== null && !wanted) {
            handle.destroy();
            return null;
        }
        if (handle === null && wanted) {
            const host = root.host();
            if (!host)
                return null;
            return (start ? startComponent : endComponent).createObject(host) as TextSelectionHandle;
        }
        return handle;
    }

    // Where the handle of a position stands, in the viewport: x and y the anchor's point (the
    // bottom of the line, editable.dart:1745-1757), width 1 if the place shows and 0 if not,
    // height the top of the line. An end has the bottom of the selection's box, which reaches
    // into the next line by half of what it has above its letters
    // (BoxHeightStyle.includeLineSpacingMiddle, flutter: widgets/editable_text.dart:2085-2089,
    // see MultilineTextField.qml); a cursor has the bottom of its line.
    function placeOf(position: int, end: bool, moved: real, text: string, cursor: rect): rect {
        if (!root.editor || !root.viewport)
            return Qt.rect(0, 0, 0, 0);
        let x = 0;
        let top = 0;
        let bottom = root.lineHeight;
        if (root.input) {
            x = root.input.positionToRectangle(position).x;
        } else {
            const box = root.area.positionToRectangle(position);
            const line = root.lines.lineAt(box);
            const corner = root.area.mapToItem(root.viewport, box.x, root.area.topPadding + line * root.lineHeight);
            x = corner.x;
            top = corner.y;
            bottom = top + root.lineHeight + (end && line < root.lines.lineCount - 1 ? root.leading / 2 : 0);
        }
        // the caret's corner, with half a pixel to spare (editable.dart:705-728)
        const slop = 0.5;
        const shows = x >= -slop && x <= root.viewport.width + slop && top >= -slop && top <= root.viewport.height + slop;
        // within the editable (editable.dart:2642-2663)
        return Qt.rect(Math.max(0, Math.min(x, root.viewport.width)), Math.max(0, Math.min(bottom, root.viewport.height)), shows ? 1 : 0, top);
    }

    // The height of a field of one line's box, without what stands below it (a supporting
    // text): the control's own unless it says otherwise
    property real fieldHeight: root.input?.height ?? 0

    // The bottom of a field of one line's box in a handle's host, below which its iOS handle
    // takes no finger (TextSelectionHandle.qml); none for a text of several lines
    function fieldBottomIn(host: Item, moved: real): real {
        if (!root.input || !host)
            return Infinity;
        return root.input.mapToItem(host, 0, root.fieldHeight).y;
    }

    // The place of a handle in its host
    function pointIn(host: Item, place: rect, moved: real): point {
        if (!host || !root.viewport)
            return Qt.point(0, 0);
        return root.viewport.mapToItem(host, place.x, place.y);
    }

    function platform(): int {
        return root.editor.Theme.platform;
    }

    // What every handle of a text that is shown and ours is (text_field.dart:1418-1444,
    // selectable_text.dart:651-672), after a change of ours
    function shouldShow(longPress: bool): bool {
        if (!root.gestures)
            return false;
        if (!root.collapsedHandle)
            return !root.collapsed;
        if (root.readOnly && root.collapsed)
            return false;
        return longPress || (root.input?.length ?? root.area?.length ?? 0) > 0;
    }

    function cursorTo(position: int) {
        if (root.input)
            root.input.cursorPosition = position;
        else
            root.area.cursorPosition = position;
    }

    // From an anchor to the cursor, in one change
    function selectRange(from: int, to: int) {
        if (root.input)
            root.input.select(from, to);
        else
            root.area.select(from, to);
    }

    function cursorPosition(): int {
        return root.input?.cursorPosition ?? root.area?.cursorPosition ?? 0;
    }

    function selectionStart(): int {
        return root.input?.selectionStart ?? root.area?.selectionStart ?? 0;
    }

    function selectionEnd(): int {
        return root.input?.selectionEnd ?? root.area?.selectionEnd ?? 0;
    }

    function length(): int {
        return root.input?.length ?? root.area?.length ?? 0;
    }

    // The position at a place of the editor
    function positionAt(x: real, y: real): int {
        if (root.input)
            return root.input.positionAt(x, y);
        return root.area.positionAt(x, y);
    }

    // The word at a position, as Qt selects it; past the end of the text a cursor there
    // (editable.dart:2208-2213)
    function selectWordAt(position: int) {
        if (position >= root.length()) {
            root.cursorTo(root.length());
            return;
        }
        root.cursorTo(position);
        if (root.input)
            root.input.selectWord();
        else
            root.area.selectWord();
    }

    // The text between two positions
    function textBetween(start: int, end: int): string {
        return root.input ? root.input.getText(start, end) : root.area.getText(start, end);
    }

    // Whether a text has a letter or a digit: a character that is neither a space nor a sign
    // of ASCII, Latin-1, the general punctuation, the arrows and symbols, the CJK signs or their
    // full-width forms. The engine of QML has no Unicode property escapes (\p{L}), which test
    // false without an error (Qt 6.11.3).
    function hasLetterOrDigit(text: string): bool {
        return /[^\s!-\/:-@\[-`{-~\u00a1-\u00bf\u00d7\u00f7\u2000-\u206f\u2190-\u2bff\u3000-\u303f\uff01-\uff0f\uff1a-\uff20\uff3b-\uff40\uff5b-\uff65]/.test(text);
    }

    // Selects Qt's word at a position and keeps it where it has a letter or a digit and ends
    // at an end (or begins at a start, -1 for either); else the cursor goes back to a place
    function keptWordAt(position: int, start: int, end: int, place: int): bool {
        root.selectWordAt(position);
        if ((start < 0 || root.selectionStart() === start) && (end < 0 || root.selectionEnd() === end) && root.hasLetterOrDigit(root.selectedText))
            return true;
        root.cursorTo(place);
        return false;
    }

    // The word that Select of the system's menu takes at the cursor, as UIKit's: the word that
    // ends at the cursor ("hello|" and "https|://" take the word before), else the one that
    // starts there ("hello |world"), else the one before the spaces before it ("music |",
    // without the spaces: whether UIKit takes them too is not settled), else Qt's word at the
    // cursor (native, measured on iOS against UITextField, where the source's system menu has
    // no Select). Qt's word decides where a word begins and ends.
    function selectWordAtCaret(position: int) {
        if (position > 0 && root.keptWordAt(position - 1, -1, position, position))
            return;
        if (position < root.length() && root.keptWordAt(position, position, -1, position))
            return;
        let back = position;
        while (back > 0 && /\s/.test(root.textBetween(back - 1, back)))
            --back;
        if (back > 0 && back < position && root.keptWordAt(back - 1, -1, back, position))
            return;
        root.selectWordAt(position);
    }

    // The nearer edge of the word at a position (editable.dart:2189-2202)
    function wordEdgeOf(position: int): int {
        if (position >= root.length())
            return root.length();
        root.selectWordAt(position);
        const start = root.selectionStart();
        return position <= start ? start : root.selectionEnd();
    }

    function focusEditor() {
        root.takeFocus();
        root.requestKeyboard();
    }

    function takeFocus() {
        if (!root.editor.activeFocus)
            root.editor.forceActiveFocus(Qt.MouseFocusReason);
    }

    // requestKeyboard (flutter: widgets/editable_text.dart:4510-4520)
    function requestKeyboard() {
        if (!root.readOnly)
            InputMethod.show();
    }

    // A tap of a finger or a stylus, at a place of the editor, as the control's TapHandler counts
    // it. Qt does its own with the release after this: it gives the focus and puts the cursor at
    // the place (Qt 6.11.3: qquicktextinput.cpp:1642-1654, qquicktextcontrol.cpp:1206-1207). So
    // what the source does is done after Qt, before the next frame (Qt.callLater), and the
    // handles stay where they were until then.
    function tapped(position: point, count: int) {
        // the finger dragged a handle: the source's pan has won it from the tap, which Qt's
        // TapHandler still reports where the finger went less than its own threshold (iOS's
        // collapsed handle, whose square lies over the text: widgets/text_selection.dart:
        // 2103-2108, gestures/arena.dart)
        if (!root.gestures || root.handleDragged)
            return;
        root.tapCount = count;
        root.tapPosition = position;
        root.tapSelectionStart = root.selectionStart();
        root.tapSelectionEnd = root.selectionEnd();
        root.tapFocused = root.editor.activeFocus;
        root.steering = true;
        Qt.callLater(root.afterTap);
    }

    function afterTap() {
        if (!root.editor || !root.steering)
            return;
        const position = root.positionAt(root.tapPosition.x, root.tapPosition.y);
        // the toolbar: shown by a double tap, taken away by a tap but on iOS, where a tap on the
        // selection or the cursor turns it on or off
        let toolbar = false;
        if (root.tapCount === 2) {
            // text_selection.dart:2953-2960
            root.selectWordAt(position);
            toolbar = true;
        } else if (root.platform() === Theme.IOS) {
            // text_selection.dart:2649-2722, the touch's way; there is no word that is spelled
            // wrong here
            const start = root.tapSelectionStart;
            const end = root.tapSelectionEnd;
            const keeps = root.tapFocused && ((start !== end && position > start && position < end) || (start === end && position === start && !root.readOnly));
            if (keeps)
                root.selectRange(start, end);
            else
                root.cursorTo(root.wordEdgeOf(position));
            const same = root.selectionStart() === start && root.selectionEnd() === end;
            toolbar = (keeps || (same && root.tapFocused && !root.readOnly)) && !root.toolbarShowing;
        } else if (root.readOnly) {
            // Qt leaves a text that cannot be edited as it was (qquicktextcontrol.cpp:1206); the
            // source puts the cursor there (text_selection.dart:2633-2648)
            root.cursorTo(position);
        }
        root.showing = root.shouldShow(false);
        root.steering = false;
        // after the handles, whose knobs the system's menu keeps clear of (openSystemMenu())
        root.showToolbar(toolbar, false);
    }

    // A long press of a finger or a stylus (text_selection.dart:2748-2793), while the finger is
    // still down. A release within Application.styleHints.mousePressAndHoldInterval still reaches
    // Qt, which puts the cursor at the place then (Qt 6.11.3: qquickpresshandler.cpp:65-82,
    // qquicktextinput.cpp:1642-1647); what was done here is done again after it (released()).
    function longPressed(position: point) {
        if (!root.gestures)
            return;
        root.steering = true;
        root.heldFocused = root.editor.activeFocus;
        const editable = root.heldFocused && !root.readOnly;
        // the keyboard only after the loupe has begun: on iOS its request costs the time of a
        // keyboard that comes, before the loupe shows
        root.takeFocus();
        const at = root.positionAt(position.x, position.y);
        // on iOS a field that can be edited, of one line or of several, goes the cursor's way
        // also without the focus, as UITextField and UITextView do (native, measured on iOS
        // against UITextField and UITextView; decision 0024), where the source selects the word
        const caretWay = editable || (root.platform() === Theme.IOS && !root.readOnly);
        root.heldWords = !((root.platform() === Theme.IOS || root.platform() === Theme.MacOS) && caretWay);
        if (root.heldWords)
            root.selectWordAt(at);
        else
            root.cursorTo(at);
        root.heldOrigin = at;
        root.lastFinger = position;
        root.heldStart = root.selectionStart();
        root.heldEnd = root.selectionEnd();
        root.holding = true;
        root.showing = root.shouldShow(true);
        root.steering = false;
        // the loupe's phase of iOS (see floatOnLines())
        root.heldFingerY = root.editor.mapToItem(root.viewport, position.x, position.y).y;
        root.floatingPhase = false;
        root.longPressDrag.hold();
        root.showMagnifier(root.editor.mapToItem(null, position.x, position.y), at);
        root.requestKeyboard();
    }

    // A move of the finger of a long press, to a place of the editor (text_selection.dart:
    // 2808-2860)
    function longPressMoved(position: point) {
        if (!root.holding || !root.gestures)
            return;
        root.lastFinger = position;
        if (root.iosTouch)
            root.trackAutoScroll(3, root.editor.mapToItem(null, position.x, position.y));
        root.steering = true;
        const at = root.positionAt(position.x, position.y);
        if (root.heldWords) {
            root.selectWordsBetween(root.heldOrigin, at);
        } else if (root.platform() === Theme.IOS) {
            root.floatOnLines(position);
        } else {
            root.cursorTo(at);
        }
        root.heldStart = root.selectionStart();
        root.heldEnd = root.selectionEnd();
        root.showing = root.shouldShow(true);
        root.steering = false;
        // no loupe once the cursor floats after a move down (see floatOnLines())
        if (root.floatingPhase)
            return;
        // on iOS the magnifier or the tool's loupe on the line of the cursor, which the long
        // press has moved, the end of its words or the cursor under the floating one (native,
        // decision 0024); elsewhere at the finger's position, as in the source
        root.showMagnifier(root.editor.mapToItem(null, position.x, position.y), root.cupertino ? root.cursorPosition() : at);
        // on iOS and macOS a long press brings the selection's extent into view, the cursor
        // here, also where nothing changed; elsewhere it does not (editable_text.dart:
        // 4755-4761, :4781-4803). On iOS the cursor stays in what shows, and the text scrolls
        // beyond it as the native one does (autoScrollStep()); the Flickables around show it.
        if (root.platform() === Theme.IOS || root.platform() === Theme.MacOS)
            root.revealCursor();
    }

    // The finger's highest y in the loupe's phase, in the viewport, while a long press of iOS
    // holds; and where the finger and the floating cursor's top were when it began to float
    property real heldFingerY: 0
    // How far down the finger goes before the floating phase begins, so that a trembling
    // finger keeps the loupe: native, measured on iOS against UITextView (29 to 30 at a line
    // of 19.1; whether it grows with the line was not measured)
    readonly property real floatingDownSlop: 30
    // Whether the floating phase has begun in this long press
    property bool floatingPhase: false
    property real floatingStartFinger: 0
    property real floatingStartY: 0
    // How fast the floating cursor goes up and down against the finger: native, measured on
    // iOS against UITextView: 0.5 to 0.58 (the finger 94 down, the cursor 55)
    readonly property real floatingRatio: 0.55

    // A long press of iOS in a field with the focus that can be edited moves the cursor as the
    // native one does (native, measured on iOS against UITextView; decision 0024), and not as
    // the source's
    // floating cursor (editable_text.dart:3795-3908):
    // - On the line of the press and while the finger goes up, the loupe shows and the cursor
    //   is on the finger's line at its x, letter by letter, line by line; a finger that goes
    //   down less than floatingDownSlop leaves it on its line.
    // - Past the end of the cursor's line the floating cursor shows at the finger's x on that
    //   line, the cursor grey at its end, and the loupe goes on (floatPastLineEnd()).
    // - The first move down, by more than floatingDownSlop, ends the loupe for this long press,
    //   and the floating cursor shows:
    //   from the line above the finger's, going up and down floatingRatio as far as the finger
    //   goes, gliding, at the finger's x, free past the ends of the lines; the cursor, drawn
    //   grey meanwhile (TextFieldCursor.qml), at the place under it, at a line's end where it
    //   is beyond it.
    // A field of one line has only the loupe's phase.
    function floatOnLines(position: point) {
        const finger = root.editor.mapToItem(root.viewport, position.x, position.y);
        // what shows of the text only: beyond it the text scrolls (autoScrollStep())
        const inside = root.clampedToView(finger);
        // down from the highest place of the loupe's phase by more than the slop
        const down = finger.y - root.heldFingerY > root.floatingDownSlop;
        if (!root.floatingPhase)
            root.heldFingerY = Math.min(root.heldFingerY, finger.y);
        if (!root.floatingPhase && (!root.area || !down)) {
            // the loupe's phase: the cursor on the finger's line while it goes up, else on its
            // own line, at the finger's x
            const at = root.viewport.mapToItem(root.editor, inside.x, inside.y);
            let line = root.lineIndex(root.cursorPosition());
            if (root.area)
                line = Math.min(line, root.lines.lineAt(Qt.rect(0, Math.max(0, at.y), 0, 0)));
            root.cursorTo(root.positionAt(at.x, root.lineMiddleIn(line)));
            root.floatPastLineEnd(finger);
            return;
        }
        if (!root.floatingPhase) {
            root.floatingPhase = true;
            root.hideMagnifier();
            if (root.floatingState !== 1)
                root.startFloating();
            const at = root.viewport.mapToItem(root.area, inside.x, inside.y);
            const line = Math.max(0, root.lines.lineAt(Qt.rect(0, Math.max(0, at.y), 0, 0)) - 1);
            root.floatingStartY = root.area.mapToItem(root.viewport, 0, root.area.topPadding + line * root.lineHeight).y;
            root.floatingStartFinger = finger.y;
        }
        // within the text and the source's margins (editable.dart:2463-2481)
        const textHeight = Math.min(root.viewport.height, root.area.contentHeight);
        const y = Math.max(-4, Math.min(root.floatingStartY + root.floatingRatio * (finger.y - root.floatingStartFinger), textHeight - root.lineHeight + 5));
        root.floatingOffset = Qt.point(Math.max(-4, Math.min(finger.x, root.viewport.width + 4)), y);
        const under = root.viewport.mapToItem(root.area, inside.x, Math.max(0, Math.min(y + root.lineHeight / 2, root.viewport.height - 1)));
        root.cursorTo(root.positionAt(under.x, under.y));
    }

    // In the loupe's phase, a finger past the end of the cursor's line shows the floating
    // cursor at its x on that line, with the cursor grey at the line's end, while the loupe
    // goes on (native, measured on iOS against UITextView); back over the text it goes at once
    function floatPastLineEnd(finger: point) {
        const position = root.cursorPosition();
        const corner = root.lineCorner(position);
        const atEnd = position === root.length() || root.lineIndex(position + 1) !== root.lineIndex(position);
        if (atEnd && finger.x > corner.x) {
            if (root.floatingState !== 1)
                root.startFloating();
            root.floatingOffset = Qt.point(Math.min(finger.x, root.viewport.width + 4), corner.y);
        } else if (root.floatingState === 1) {
            root.floatingDone();
        }
    }

    // The middle of a line, in the editor
    function lineMiddleIn(line: int): real {
        if (root.input)
            return root.input.height / 2;
        return root.area.topPadding + (line + 0.5) * root.lineHeight;
    }

    // The words from the one at a position to the one at another, from the first word's start
    // when it comes first, else from its end (editable.dart:2158-2184)
    function selectWordsBetween(from: int, to: int) {
        root.selectWordAt(from);
        const fromStart = root.selectionStart();
        const fromEnd = root.selectionEnd();
        let toStart = fromStart;
        let toEnd = fromEnd;
        if (to !== from) {
            root.selectWordAt(to);
            toStart = root.selectionStart();
            toEnd = root.selectionEnd();
        }
        if (fromStart < toEnd)
            root.selectRange(fromStart, toEnd);
        else
            root.selectRange(fromEnd, toStart);
    }

    // The finger of a long press is up, or was taken from the control: the magnifier goes
    // (text_selection.dart:2962-2966)
    // Where its finger was last: one lifted outside the field takes the loupe and the floating
    // cursor away at once, on iOS (decision 0024); the source's floating cursor goes back to
    // the cursor in 125 ms
    property point lastFinger

    // Another finger's tap while a long press of iOS holds shows the menu or the toolbar for
    // the cursor or the selection there, as the native one does after it (native, measured
    // on iOS against UITextView); the long press goes on with its finger
    function otherFingerTapped() {
        if (root.holding && root.iosTouch)
            root.showToolbar(true, false);
    }

    function released() {
        if (!root.holding)
            return;
        root.floatingPhase = false;
        root.holding = false;
        root.longPressDrag.stop();
        root.hideMagnifier();
        root.stopAutoScroll();
        // the field: a TextField's whole box, the part of a text of several lines that shows
        const field = root.input ?? root.viewport;
        const outside = field !== null && !field.contains(root.editor.mapToItem(field, root.lastFinger.x, root.lastFinger.y));
        if (root.iosTouch && outside) {
            if (root.floatingState === 1)
                root.floatingDone();
        } else {
            root.endFloating();
        }
        root.steering = true;
        Qt.callLater(root.afterRelease);
    }

    function startFloating() {
        root.floatingBack = 0;
        root.floatingState = 1;
        if (root.floatingCursorItem === null)
            root.floatingCursorItem = floatingComponent.createObject(root.editor) as Item;
    }

    // At the release, back to the cursor's place: the corner of its caret, with the caret's
    // middle half of a line below (editable_text.dart:3863-3866)
    function endFloating() {
        if (root.floatingState !== 1)
            return;
        const position = root.selectionEnd();
        const corner = root.lineCorner(position);
        root.floatingFrom = root.floatingOffset;
        root.floatingTo = Qt.point(corner.x + root.caretShift(corner.x), corner.y);
        root.floatingState = 2;
        floatingMotion.restart();
    }

    // gone at once, as the magnifier (hideMagnifier())
    function floatingDone() {
        root.floatingState = 0;
        if (root.floatingCursorItem !== null) {
            root.floatingCursorItem.visible = false;
            root.floatingCursorItem.destroy();
        }
        root.floatingCursorItem = null;
    }

    // What the caret of iOS stands before its place: 2 pixels of the screen, not before the
    // start of the text (TextFieldCursor.qml)
    function caretShift(x: real): real {
        return Math.max(-2 / root.editor.Screen.devicePixelRatio, -x);
    }

    // The finger's place less half of a line, kept within the text and the margins
    // (editable.dart:2463-2481; the origin is not reset for a long press, :3818-3820)
    function floatingBounded(finger: point): point {
        const textWidth = root.input ? root.input.contentWidth : root.area.contentWidth;
        const textHeight = root.input ? root.lineHeight : root.area.contentHeight;
        const right = Math.min(root.viewport.width, textWidth) + 4;
        const bottom = Math.min(root.viewport.height, textHeight) - root.lineHeight + 5;
        return Qt.point(Math.max(-4, Math.min(finger.x, right)), Math.max(-4, Math.min(finger.y - root.lineHeight / 2, bottom)));
    }

    // How far the floating cursor's middle is from the cursor's, at a position
    function floatingDistance(offset: point, position: int, moved: real): real {
        if (!root.viewport || !root.editor)
            return Infinity;
        const corner = root.lineCorner(position);
        const caretX = corner.x + root.caretShift(corner.x) + root.cursorWidth / 2;
        const caretY = corner.y + root.lineHeight / 2;
        return Math.hypot(offset.x + root.cursorWidth / 2 - caretX, offset.y + (root.lineHeight + 2) / 2 - caretY);
    }

    // The floating cursor's rectangle in the editor
    function floatingPlace(state: int, offset: point, from: point, to: point, back: real, moved: real): rect {
        if (!root.viewport || !root.editor)
            return Qt.rect(0, 0, 0, 0);
        const done = state === 2 ? back : 0;
        const x = state === 2 ? from.x + (to.x - from.x) * back : offset.x;
        const y = state === 2 ? from.y + (to.y - from.y) * back : offset.y;
        // _kFloatingCursorSizeIncrease, less as it goes back (editable.dart:2553-2559)
        const growX = 0.5 * (1 - done);
        const growY = 1 * (1 - done);
        const corner = root.viewport.mapToItem(root.editor, x - growX, y - growY);
        return Qt.rect(corner.x, corner.y, root.cursorWidth + 2 * growX, root.lineHeight + 2 + 2 * growY);
    }

    readonly property NumberAnimation floatingMotion: NumberAnimation {
        target: root
        property: "floatingBack"
        from: 0
        to: 1
        // the slide to the grey cursor at the release: native, measured on iOS against UITextView,
        // about 0.15 s, where the source's _floatingCursorResetTime is 125 ms; Curves.decelerate
        // (editable_text.dart:2619, :3854-3858)
        duration: 150
        easing.type: Easing.OutQuad

        onFinished: root.floatingDone()
    }

    readonly property Component floatingComponent: Component {
        Rectangle {
            id: floating

            readonly property rect place: root.floatingPlace(root.floatingState, root.floatingOffset, root.floatingFrom, root.floatingTo, root.floatingBack, root.moved)
            // the cursor's color at 0.75 in the source (editable.dart:3078), on iOS at 1, as
            // opaque as the cursor itself: native, measured on iOS against UITextView
            readonly property real tintOpacity: root.iosTouch ? 1 : 0.75

            // above the text and the cursor
            z: 2
            x: floating.place.x
            y: floating.place.y
            width: floating.place.width
            height: floating.place.height
            radius: 1
            antialiasing: true
            color: Qt.rgba(root.cursorColor.r, root.cursorColor.g, root.cursorColor.b, root.cursorColor.a * floating.tintOpacity)
        }
    }

    function afterRelease() {
        if (!root.editor || !root.steering)
            return;
        root.selectRange(root.heldStart, root.heldEnd);
        root.steering = false;
        // onSingleLongTapEnd (text_selection.dart:2871-2876); on iOS after a long press that
        // went the cursor's way, whether it rested or moved, only in a text of several lines
        // that had the focus when it began, as UITextView's, not in a field of one line, as
        // UITextField's (native, measured on iOS against UITextView and UITextField)
        if (root.platform() !== Theme.IOS || root.heldWords || (root.area !== null && root.heldFocused))
            root.showToolbar(true, false);
    }

    // Where a handle stands in the scene
    function sceneBottom(place: rect): real {
        return root.viewport.mapToItem(null, place.x, place.y).y;
    }

    // A handle was dragged by the finger that is up now, until the events of its release are done
    property bool handleDragged: false

    function dragStarted(start: bool, scenePosition: point) {
        // the long press keeps its finger, and another finger drags no handle meanwhile
        // (native on iOS, decision 0024)
        if (root.holding)
            return;
        root.handleDragged = true;
        // the magnifier that a drag shows takes the toolbar away (text_selection.dart:1174-1181)
        root.showToolbar(false, false);
        root.dragging = start ? 1 : 2;
        root.dragPosition = scenePosition.y;
        const place = start ? root.startPlace : root.endPlace;
        // the middle of the line the handle points to (text_selection.dart:724-731)
        root.dragTarget = root.sceneBottom(place) - root.lineHeight / 2 - scenePosition.y;
        root.dragStartStart = root.selectionStart();
        root.dragStartEnd = root.selectionEnd();
        // the magnifier at the finger, on the line the handle points to (text_selection.dart:
        // 720-753, :890-923)
        const line = root.editor.mapFromItem(null, scenePosition.x, scenePosition.y + root.dragTarget);
        root.showMagnifier(scenePosition, root.positionAt(line.x, line.y));
    }

    // The y of the handle after a drag: it goes by whole lines, when the finger has gone as far
    // (text_selection.dart:777-787)
    function handleY(dragY: real, handleY: real): real {
        const distance = dragY - handleY;
        const lines = (distance < 0 ? -1 : 1) * Math.floor(Math.abs(distance) / root.lineHeight);
        return handleY + lines * root.lineHeight;
    }

    // text_selection.dart:789-880, :926-1017
    function dragMoved(start: bool, scenePosition: point) {
        if (!root.editor || root.lineHeight <= 0 || root.dragging === 0)
            return;
        root.dragPosition = root.handleY(scenePosition.y, root.dragPosition);
        let target = root.editor.mapFromItem(null, scenePosition.x, root.dragPosition + root.dragTarget);
        if (root.iosTouch) {
            // what shows of the text only: beyond it the text scrolls (autoScrollStep())
            root.trackAutoScroll(start ? 1 : 2, scenePosition);
            const inside = root.clampedToView(root.editor.mapToItem(root.viewport, target.x, target.y));
            target = root.viewport.mapToItem(root.editor, inside.x, inside.y);
        }
        const position = root.positionAt(target.x, target.y);
        root.steering = true;
        // the position the magnifier follows: the dragged end, or for the start on iOS the
        // smaller end; none where the drag changes nothing (text_selection.dart:817-880,
        // :952-1016)
        let magnified = position;
        const oldStart = root.selectionStart();
        const oldEnd = root.selectionEnd();
        if (root.cupertino) {
            // the dragged handle becomes the extent, also past the other end
            const anchor = start ? root.dragStartEnd : root.dragStartStart;
            if (root.dragStartStart === root.dragStartEnd) {
                root.cursorTo(position);
            } else {
                root.selectRange(anchor, position);
                if (start)
                    magnified = Math.min(position, anchor);
            }
        } else if (root.collapsed) {
            root.cursorTo(position);
        } else if (start) {
            // the cursor at the start, the base that changes, for it to be brought into view
            if (position < root.selectionEnd())
                root.selectRange(root.selectionEnd(), position);
            else
                magnified = -1;
        } else if (position > root.selectionStart()) {
            root.selectRange(root.selectionStart(), position);
        } else {
            magnified = -1;
        }
        // a drag keeps the handles (cause drag, text_field.dart:1418-1444)
        root.showing = root.shouldShow(false);
        root.steering = false;
        // a change brings the end that changed into view, which is where the cursor is:
        // the extent on iOS and macOS, else the base where it changed, the extent where not
        // (editable_text.dart:4755-4761, :4781-4803)
        if (root.selectionStart() !== oldStart || root.selectionEnd() !== oldEnd)
            root.revealCursor();
        if (magnified >= 0)
            root.showMagnifier(scenePosition, magnified);
    }

    // Keeps the line of the field's caret on the screen while it and the page around it are
    // scrolled: the control's CaretReveal while it has the focus (caretreveal.h)
    property CaretReveal caretReveal: null

    // What a drag of the selection or a long press brings into view (EditableText.bringIntoView,
    // editable_text.dart:5171-5177): the cursor, which the drag puts at the end that is to show.
    // A field of one line scrolls to it by itself (TextInput's autoScroll), one of several lines
    // in its viewport, and the Flickables around show its line, at once and without
    // scrollPadding (RenderObject.showOnScreen). The text moves only as far as the finger has
    // gone: a finger held still beyond the edge scrolls no further, as in the source.
    function revealCursor() {
        // on iOS not in the field's own viewport, which scrolls as the native one does only
        // while the finger is held beyond it (autoScrollStep())
        root.caretReveal?.showCaretOnScreen(!root.iosTouch);
    }

    // The scrolling of iOS while a finger that drags a handle or holds a long press is beyond
    // what shows of the text, as long as it is there: native, measured on iOS against
    // UITextView, where the source scrolls only as far as the finger moves (revealCursor());
    // decision 0024.
    // - A field of one line: from more than autoScrollMarginLine beyond the left or right edge
    //   of its box, at autoScrollSpeedLine, steady (native, measured on iOS against
    //   UITextField: none at 8 pt outside, from about 15 pt; 150 a second at 15).
    // - A text of several lines: from more than autoScrollMarginLines above or below what
    //   shows, after autoScrollDelay, faster the longer it is held: autoScrollSpeeds after the
    //   times in autoScrollTimes (none at its edge, after 0.1 s at 10 beyond it, about 60,
    //   then 400, then 700 to 900 a second, 553 in 1.2 s).
    // Meanwhile what the finger selects stays in what shows (clampedToView()).
    readonly property real autoScrollMarginLine: 12
    readonly property real autoScrollSpeedLine: 150
    readonly property real autoScrollMarginLines: 5
    readonly property real autoScrollDelay: 0.1
    readonly property list<real> autoScrollTimes: [0.1, 0.4, 0.7]
    readonly property list<real> autoScrollSpeeds: [60, 400, 830]
    // What drives it: 1 the start handle, 2 the end handle, 3 a long press; the finger in the
    // scene; the way it scrolls, -1 back, 1 on, 0 not; how long it has; what of a letter is due
    property int autoScrollKind: 0
    property point autoScrollFinger
    property int autoScrollDirection: 0
    property real autoScrollHeld: 0
    property real autoScrollCarry: 0
    readonly property bool autoScrolling: root.autoScrollDirection !== 0 && (root.dragging !== 0 || root.holding || root.mouseSelection.dragging)
    // A mouse's drag on macOS (kind 4), which the source has not (it scrolls only as far as the
    // mouse moves): in a field of one line from the edge of its text on, steady at
    // autoScrollSpeedMouse, and beyond autoScrollJumpMouse to the text's end or start at once
    // (native, measured on macOS against NSTextField: about 7.8 every 0.1 s at 5 outside, at once
    // at 40; where the jump begins is not measured: between 5 (steps) and 40 (at once)
    // measured; 22.5 taken). A text of several lines from the field's visible edge on
    // (outline), not on its padding, by pixels: at once and then every autoScrollTickMouse by 1
    // more than the mouse is beyond that edge, the same at the top and at the bottom (native,
    // measured on macOS against NSTextView, from the edge of its scroll view: 5 beyond about 60
    // a second, 20 about 205, 60 610, 120 1210)
    readonly property real autoScrollMarginMouse: 0
    readonly property real autoScrollSpeedMouse: 78
    readonly property real autoScrollJumpMouse: 22.5
    readonly property real autoScrollTickMouse: 0.1
    // The mouse is beyond autoScrollJumpMouse; how far it is beyond what shows of several lines
    property bool autoScrollFar: false
    property real autoScrollBeyond: 0
    // While a finger of iOS drags a handle or holds a long press, and while a mouse drags in
    // several lines on macOS, the field's own viewport scrolls only as above, not to the cursor
    // (MultilineTextField.qml): NSTextView's drag scrolls nothing else, also not on a line that
    // shows in part
    readonly property bool keepsViewport: root.iosTouch && (root.dragging !== 0 || root.holding) || root.area !== null && root.mouseSelection.dragging

    // The steps go by the wall clock, in ms: FrameAnimation's frameTime is what the render loop
    // advances its animations by, which with the threaded loop of iOS is the display's refresh
    // interval per frame, whatever the frame took (Qt Quick Scene Graph, "Driving Animations")
    property real autoScrollClock: 0

    readonly property FrameAnimation autoScroller: FrameAnimation {
        running: root.autoScrolling

        onRunningChanged: {
            if (root.autoScroller.running)
                root.autoScrollClock = Date.now();
        }
        onTriggered: {
            const now = Date.now();
            const seconds = (now - root.autoScrollClock) / 1000;
            root.autoScrollClock = now;
            root.autoScrollStep(seconds);
        }
    }

    // A place of the viewport kept within what shows
    function clampedToView(place: point): point {
        return Qt.point(Math.max(0, Math.min(place.x, root.viewport.width)), Math.max(0, Math.min(place.y, root.viewport.height - 1)));
    }

    // Where the finger is against what shows, and so whether and which way it scrolls
    function trackAutoScroll(kind: int, scenePosition: point) {
        root.autoScrollKind = kind;
        root.autoScrollFinger = scenePosition;
        const mouse = kind === 4;
        let direction = 0;
        root.autoScrollFar = false;
        if (root.input) {
            // a finger from the field's box, the mouse from the text's part of it
            const edge = mouse ? root.viewport : root.input;
            const at = edge.mapFromItem(null, scenePosition.x, scenePosition.y);
            const margin = mouse ? root.autoScrollMarginMouse : root.autoScrollMarginLine;
            if (at.x < -margin)
                direction = -1;
            else if (at.x > edge.width + margin)
                direction = 1;
            root.autoScrollFar = mouse && (at.x < -root.autoScrollJumpMouse || at.x > edge.width + root.autoScrollJumpMouse);
        } else if (root.area && root.viewport instanceof Flickable) {
            // a finger from what shows of the text, the mouse from the field's visible edge,
            // as NSTextView's from that of its scroll view
            const edge = mouse && root.outline !== null ? root.outline : root.viewport;
            const at = edge.mapFromItem(null, scenePosition.x, scenePosition.y);
            const margin = mouse ? root.autoScrollMarginMouse : root.autoScrollMarginLines;
            if (at.y < -margin)
                direction = -1;
            else if (at.y > edge.height + margin)
                direction = 1;
            root.autoScrollBeyond = direction < 0 ? -at.y : direction > 0 ? at.y - edge.height : 0;
        }
        if (direction !== root.autoScrollDirection) {
            root.autoScrollHeld = 0;
            root.autoScrollCarry = 0;
        }
        root.autoScrollDirection = direction;
    }

    // The end of the drag or the long press: the next one begins without scrolling
    function stopAutoScroll() {
        root.autoScrollDirection = 0;
        root.autoScrollHeld = 0;
        root.autoScrollCarry = 0;
    }

    function autoScrollStep(seconds: real) {
        if (!root.autoScrolling)
            return;
        root.autoScrollHeld += seconds;
        if (root.area)
            root.autoScrollLines(seconds);
        else
            root.autoScrollLine(seconds);
    }

    // Several lines: the viewport scrolls, and the finger, where it is, selects again; the
    // mouse's steps are due when what is left of the tick (autoScrollCarry) has run out
    function autoScrollLines(seconds: real) {
        let way = 0;
        if (root.autoScrollKind === 4) {
            root.autoScrollCarry -= seconds;
            let steps = 0;
            while (root.autoScrollCarry <= 0) {
                root.autoScrollCarry += root.autoScrollTickMouse;
                ++steps;
            }
            way = steps * (root.autoScrollBeyond + 1);
        } else {
            if (root.autoScrollHeld < root.autoScrollDelay)
                return;
            let speed = root.autoScrollSpeeds[0];
            for (let i = 0; i < root.autoScrollTimes.length; ++i) {
                if (root.autoScrollHeld >= root.autoScrollTimes[i])
                    speed = root.autoScrollSpeeds[i];
            }
            way = speed * seconds;
        }
        if (way === 0)
            return;
        const flick = root.viewport as Flickable;
        const most = Math.max(0, flick.contentHeight - flick.height);
        const contentY = Math.max(0, Math.min(flick.contentY + root.autoScrollDirection * way, most));
        if (contentY === flick.contentY)
            return;
        flick.contentY = contentY;
        root.followFinger();
    }

    // One line: the end the finger drags goes on letter by letter beyond what shows, as fast as
    // the speed; the field scrolls to it (TextInput's autoScroll)
    function autoScrollLine(seconds: real) {
        const mouse = root.autoScrollKind === 4;
        if (mouse && root.autoScrollFar) {
            root.steering = true;
            root.input.moveCursorSelection(root.autoScrollDirection > 0 ? root.length() : 0);
            root.steering = false;
            return;
        }
        root.autoScrollCarry += (mouse ? root.autoScrollSpeedMouse : root.autoScrollSpeedLine) * seconds;
        let position = root.cursorPosition();
        let moved = false;
        while (true) {
            const next = position + root.autoScrollDirection;
            if (next < 0 || next > root.length())
                break;
            const width = Math.abs(root.input.positionToRectangle(next).x - root.input.positionToRectangle(position).x);
            if (root.autoScrollCarry < width)
                break;
            root.autoScrollCarry -= width;
            position = next;
            moved = true;
        }
        if (!moved)
            return;
        if (root.autoScrollKind === 3) {
            root.longPressScrolledTo(position);
            return;
        }
        root.steering = true;
        if (root.autoScrollKind === 4)
            root.input.moveCursorSelection(position);
        else if (root.autoScrollKind === 3 || root.dragStartStart === root.dragStartEnd)
            root.cursorTo(position);
        else
            root.selectRange(root.autoScrollKind === 1 ? root.dragStartEnd : root.dragStartStart, position);
        root.steering = false;
        root.showMagnifier(root.autoScrollFinger, position);
    }

    // A long press goes on beyond what shows as its moves do: word by word where it selects
    // words, in a field of one line that can only be read (no native counterpart; as the
    // multi-line path), else with the cursor; its release keeps what it reached
    function longPressScrolledTo(position: int) {
        root.steering = true;
        if (root.heldWords) {
            root.selectWordsBetween(root.heldOrigin, position);
            // what the words reach beyond the position has scrolled by too
            const reached = root.cursorPosition();
            root.autoScrollCarry -= Math.abs(root.input.positionToRectangle(reached).x - root.input.positionToRectangle(position).x);
        } else {
            root.cursorTo(position);
        }
        root.heldStart = root.selectionStart();
        root.heldEnd = root.selectionEnd();
        root.steering = false;
        root.showMagnifier(root.autoScrollFinger, root.cursorPosition());
    }

    // The finger selects again where it is, after the text has moved under it
    function followFinger() {
        if (root.autoScrollKind === 4) {
            // the mouse's selection goes on to where it is, from Qt's own anchor
            const at = root.area.mapFromItem(null, root.autoScrollFinger.x, root.autoScrollFinger.y);
            root.area.moveCursorSelection(root.area.positionAt(at.x, at.y), root.area.mouseSelectionMode);
            return;
        }
        if (root.autoScrollKind === 3)
            root.longPressMoved(root.editor.mapFromItem(null, root.autoScrollFinger.x, root.autoScrollFinger.y));
        else
            root.dragMoved(root.autoScrollKind === 1, root.autoScrollFinger);
    }

    // The toolbar of the selection (text_selection_toolbar.dart) on Android and iOS, the pointer's
    // menu (desktop_text_selection_toolbar.dart) on Fuchsia, with the buttons of a finger, and on
    // Linux, macOS and Windows (adaptive_text_selection_toolbar.dart:258-339; macOS and iOS by
    // decision 0023). The menu that a finger shows stands at the middle of the selection's top.
    // When, by the framework; text_selection.dart where no file is named:
    // - A double tap and the end of a long press of a finger show it, on every platform
    //   (:2461-2483, :2953-2960, :2871-2876), a
    //   tap takes it away (:2617-2641), on iOS a tap on the selection or on the cursor turns it on
    //   and off (:2649-2722), and so does a tap on the collapsed handle (text_field.dart:1493-1497,
    //   which also takes the handles with it). The drag of a handle takes it away (:1174-1181); at
    //   its end it comes back over a selection that is not empty (:1019-1039).
    // - A secondary click, with the mouse or a touchpad, on every platform (:2891-2946): on iOS
    //   and macOS it selects the word unless it is in the selection of a text with the focus and
    //   shows it; elsewhere it puts the cursor there in a text without the focus and turns it on
    //   or off. It stands at the pointer then (editable_text.dart:3210-3215). On the platforms of
    //   a finger that is the toolbar, without handles (:2928-2943, text_field.dart:1418-1424).
    // - A click of the mouse in the text takes it away (:2461-2541, :2617-2641), and so do every
    //   change that is not its own (typing), the loss of the focus, and Escape, which leaves the
    //   handles (editable_text.dart:5642-5648).
    // - Its actions do what the framework's do (editable_text.dart:2766-2990): Cut and Paste take
    //   it and the handles away; Copy takes it away and, on Android and Fuchsia, leaves the
    //   cursor at the end of the selection; Select all keeps it on the platforms of a finger;
    //   Share keeps it.
    // - On Android and iOS a scroll of the text or of a Flickable around it puts it away; when
    //   the scroll ends and nothing has changed, it comes back if the selection is in view
    //   (editable_text.dart:4267-4273, :4300-4458).
    // It fades in when it comes and out while no end of the selection is in view (:425-432,
    // :1937-1960), and goes at once.
    //
    // On iOS it is the system's edit menu where a tool shows it (Theme.selectionMenu), as the
    // source shows SystemContextMenu in a field that can be edited (material_ui's
    // text_field.dart:928-935; flutter: widgets/system_context_menu.dart:130-148), with the same
    // actions, pointing at the selection's box (:69-90); it goes when the toolbar would, and a
    // menu that the system closes is the toolbar hidden (:88). Else, and for a text that cannot
    // be edited, cupertino_ui's toolbar.
    //
    // Differences: it stands at a secondary click
    // only when one opened it; the source keeps the last one's place for every later toolbar of
    // the field (flutter: rendering/editable.dart:2041-2044). Look Up, Search Web, Live Text and
    // the platform's text processing are not ported.
    property bool toolbarShowing: false
    // Where a secondary click was, in the editor, while the toolbar stands there
    property bool atPointer: false
    property point pointer
    // The toolbar was put away by a scroll, with the selection it had then
    property bool scrollHidden: false
    property int scrollStart: 0
    property int scrollEnd: 0
    property string scrollText

    readonly property bool obscured: root.input ? root.input.echoMode !== TextInput.Normal : false
    // Whether the clipboard has a text, asked at the source's moments (clipboardstatus.h): after
    // Copy and Cut, when the toolbar shows, when the app is active again. Only for the style's
    // controls: without an editor it asks nothing, as the platform's controls need no answer.
    readonly property ClipboardStatus clipboardStatus: ClipboardStatus {
        editor: root.styleControls ? root.editor : null
    }
    readonly property bool canPaste: root.clipboardStatus.pasteable
    readonly property string selectedText: root.input?.selectedText ?? root.area?.selectedText ?? ""

    // The buttons, in their order (editable_text.dart:2147-2197, the conditions :2649-2734;
    // selectable_text.dart has its own text, which can only be read). The share button is
    // there only where the app takes the text (Theme.selectionShare).
    readonly property list<string> actions: {
        const actions = [];
        const platform = root.editor?.Theme.platform ?? Theme.Android;
        const selection = !root.collapsed && !root.obscured;
        const length = root.input?.length ?? root.area?.length ?? 0;
        const start = root.input?.selectionStart ?? root.area?.selectionStart ?? 0;
        const end = root.input?.selectionEnd ?? root.area?.selectionEnd ?? 0;
        const share = (platform === Theme.Android || platform === Theme.IOS) && selection && root.selectedText.trim() !== "" && (root.editor?.Theme.selectionShare ?? false);
        let selectAll = !(root.readOnly && root.obscured);
        if (platform === Theme.MacOS)
            selectAll = false;
        else if (platform === Theme.IOS)
            selectAll = selectAll && length > 0 && root.collapsed;
        else
            selectAll = selectAll && length > 0 && !(start === 0 && end === length);
        if (selection && !root.readOnly)
            actions.push("cut");
        if (selection)
            actions.push("copy");
        if (!root.readOnly && root.canPaste)
            actions.push("paste");
        // on Android before Select all, elsewhere after it (:2165-2166)
        if (share && platform === Theme.Android)
            actions.push("share");
        if (selectAll)
            actions.push("selectAll");
        if (share && platform !== Theme.Android)
            actions.push("share");
        return actions;
    }
    // MaterialLocalizations (material_localizations.dart:1197-1221), on iOS
    // CupertinoLocalizations (cupertino_ui: localizations.dart:524-548)
    readonly property list<string> labels: root.actions.map(action => root.labelOf(action, root.cupertino))

    function labelOf(action: string, cupertino: bool): string {
        if (action === "cut")
            return qsTr("Cut");
        if (action === "copy")
            return qsTr("Copy");
        if (action === "paste")
            return qsTr("Paste");
        if (action === "share")
            return cupertino ? qsTr("Share...") : qsTr("Share");
        return cupertino ? qsTr("Select All") : qsTr("Select all");
    }

    // The toolbar while it is there
    readonly property bool toolbarWanted: root.styleControls && root.focused && root.toolbarShowing && root.actions.length > 0
    property Item toolbar: null
    onToolbarWantedChanged: root.renewToolbar()
    onTouchToolbarChanged: root.rebuildToolbar()
    onCupertinoChanged: root.rebuildToolbar()
    onCupertinoDesktopChanged: root.rebuildToolbar()

    function rebuildToolbar() {
        root.toolbar?.destroy();
        root.toolbar = null;
        root.closeSystemMenu();
        root.renewToolbar();
    }

    // The tool whose system's edit menu shows for this text (see above), while it shows: the
    // one that showed it is the one that hides it, whatever the text's tool is by then.
    // var: the tool is called by name, whatever its type (Theme)
    property var shownMenu: null
    readonly property bool systemMenuOpen: root.shownMenu !== null
    // macOS, with the source's desktop parts of cupertino_ui and the mouse of NSTextView
    // (decision 0024); its context menu is the system's of a tool for every text, as
    // NSTextView's is, at the pointer
    readonly property bool macDesktop: (root.editor?.Theme.platform ?? Theme.Android) === Theme.MacOS
    // Its menu drawn by cupertino_ui, or the Material one (Theme.selectionLook)
    readonly property bool cupertinoDesktop: root.macDesktop && !root.materialLook

    // The tool that shows the system's edit menu of this text now, or null. Asked as it is
    // now, from the field's theme: a binding may not have heard yet of what changed
    function systemMenu(): var {
        // the system's parts are not the Material ones
        if (!root.styleControls || root.materialLook)
            return null;
        const platform = root.editor.Theme.platform;
        if ((platform === Theme.IOS && root.collapsedHandle && !root.readOnly) || platform === Theme.MacOS)
            return root.editor.Theme.selectionMenu ?? null;
        return null;
    }

    function systemMenuSupported(): bool {
        const menu = root.systemMenu();
        return menu !== null && menu.supported === true;
    }

    // Shows the system's menu, or shows it again with what changed; false where it is not shown
    function openSystemMenu(): bool {
        if (!root.systemMenuSupported()) {
            root.closeSystemMenu();
            return false;
        }
        const menu = root.systemMenu();
        // another tool's menu that shows goes first
        if (root.shownMenu !== null && root.shownMenu !== menu)
            root.closeSystemMenu();
        const box = root.withKnobs(root.selectionBox());
        const corner = root.viewport.mapToItem(root.editor, box.x, box.y);
        // a secondary click's menu at the pointer, an empty rectangle there
        const rect = root.atPointer ? Qt.rect(root.pointer.x, root.pointer.y, 0, 0) : Qt.rect(corner.x, corner.y, box.width, box.height);
        const shown = menu.show(root.editor, rect, root.menuActions, root.selectedText) === true;
        root.shownMenu = shown ? menu : null;
        return shown;
    }

    // A box of the viewport grown by the drawn handles that show, the knobs of iOS among them:
    // what UITextView gives the system's menu as its target, which the menu keeps clear of, so
    // that the knobs take the finger (native, measured on iOS against UITextView)
    function withKnobs(box: rect): rect {
        let left = box.x;
        let top = box.y;
        let right = box.x + box.width;
        let bottom = box.y + box.height;
        for (const item of [root.startHandleItem, root.endHandleItem]) {
            if (!item || root.collapsed)
                continue;
            const corner = item.mapToItem(root.viewport, 0, 0);
            left = Math.min(left, corner.x);
            top = Math.min(top, corner.y);
            right = Math.max(right, corner.x + item.width);
            bottom = Math.max(bottom, corner.y + item.height);
        }
        return Qt.rect(left, top, right - left, bottom - top);
    }

    function reopenSystemMenu() {
        if (root.toolbarWanted && !root.systemMenuOpen && root.toolbar === null)
            root.openSystemMenu();
    }

    function closeSystemMenu() {
        const menu = root.shownMenu;
        if (menu === null)
            return;
        root.shownMenu = null;
        menu.hide();
    }

    readonly property Connections systemMenuWatch: Connections {
        function onTriggered(action: string, text: string) {
            if (!root.systemMenuOpen)
                return;
            // the system's menu has gone with the choice
            root.shownMenu = null;
            if (action === "paste" && text !== "") {
                root.pasteText(text);
                root.showToolbar(false, false);
            } else if (action === "lookUp") {
                // the system shows it, and the menu is gone (flutter: widgets/
                // system_context_menu.dart:88)
                root.showToolbar(false, false);
            } else {
                root.trigger(action);
            }
            // what keeps the toolbar (Select all, Share) shows the menu again, after what the
            // tool says of the menu that went
            if (root.toolbarWanted)
                Qt.callLater(root.reopenSystemMenu);
        }

        // closed by the system: the toolbar is hidden, the handles stay
        // (flutter: widgets/system_context_menu.dart:88)
        function onClosed() {
            if (!root.systemMenuOpen)
                return;
            root.shownMenu = null;
            root.showToolbar(false, false);
        }

        target: root.shownMenu
        ignoreUnknownSignals: true
    }

    // What the actions change while the system's menu shows, it shows again with
    // (SystemContextMenu builds again, flutter: widgets/system_context_menu.dart:220-230)
    onMenuActionsChanged: {
        if (root.systemMenuOpen && root.toolbarWanted)
            root.openSystemMenu();
    }

    // The system menu's actions: the toolbar's, and Look Up for a selection that is not empty,
    // after Select all and before Share (flutter: widgets/editable_text.dart:2140-2197,
    // lookUpEnabled at :2700-2708; widgets/system_context_menu.dart:158-190). The system
    // looks it up itself. The style's toolbar has no Look Up, which it cannot do.
    // For the cursor of a text that is not empty and not hidden, Select after Paste and
    // before Select all, where Select all is or would be, as UIKit's (native, measured on iOS
    // against UITextView and UITextField, where the source's system menu has no Select:
    // system_context_menu.dart:159-192 maps the toolbar's buttons only, services/
    // text_input.dart:3135-3353 has no such item); the tool gets the name "select". The
    // style's toolbars have no Select, as the source's.
    // Worked out only with the style's controls, the only ones it is for.
    readonly property list<string> menuActions: {
        if (!root.styleControls)
            return [];
        const actions = root.actions.slice();
        // iOS only, as lookUpEnabled; on macOS the system's menu (a tool) has the native
        // entries itself, and the style's the source's
        if (!root.cupertino)
            return actions;
        if (root.collapsed) {
            if (!root.obscured && (root.input?.length ?? root.area?.length ?? 0) > 0) {
                const all = actions.indexOf("selectAll");
                const share = actions.indexOf("share");
                actions.splice(all >= 0 ? all : share >= 0 ? share : actions.length, 0, "select");
            }
            return actions;
        }
        if (root.obscured || root.selectedText.trim() === "")
            return actions;
        const share = actions.indexOf("share");
        actions.splice(share < 0 ? actions.length : share, 0, "lookUp");
        return actions;
    }

    // A text the system's Paste gave, in place of the selection (the source's paste,
    // flutter: widgets/editable_text.dart:2860-2890)
    function pasteText(text: string) {
        const start = root.selectionStart();
        const end = root.selectionEnd();
        root.steering = true;
        if (root.input) {
            root.input.remove(start, end);
            root.input.insert(start, text);
        } else {
            root.area.remove(start, end);
            root.area.insert(start, text);
        }
        root.showing = false;
        root.steering = false;
    }

    function renewToolbar() {
        if (!root.toolbarWanted)
            root.closeSystemMenu();
        else if (root.toolbar === null && !root.systemMenuOpen && root.openSystemMenu())
            return;
        if (root.toolbar !== null && !root.toolbarWanted) {
            root.toolbar.destroy();
            root.toolbar = null;
        } else if (root.toolbar === null && root.toolbarWanted) {
            const host = root.host();
            if (host)
                root.toolbar = (!root.touchToolbar ? (root.cupertinoDesktop ? cupertinoDesktopComponent : menuComponent) : root.cupertino ? cupertinoToolbarComponent : toolbarComponent).createObject(host) as Item;
        }
    }

    // showToolbar() and hideToolbar() of the framework, at a secondary click's place or not
    function showToolbar(shown: bool, atPointer: bool) {
        // the clipboard is asked when the toolbar comes (flutter: widgets/editable_text.dart:
        // 5193-5202)
        if (shown && !root.toolbarShowing)
            root.clipboardStatus.update();
        root.atPointer = shown && atPointer;
        root.scrollHidden = false;
        root.toolbarShowing = shown;
        if (!shown)
            root.scrollers = [];
    }

    // A tap on a handle: the collapsed one turns the toolbar on and off, and takes the handles
    // along when it turns it off (text_field.dart:1493-1497, editable_text.dart:5228-5235)
    function handleTapped() {
        if (!root.collapsed)
            return;
        if (root.toolbarShowing) {
            root.showToolbar(false, false);
            root.showing = false;
        } else {
            root.showToolbar(true, false);
        }
    }

    function dragEnded() {
        if (root.dragging === 0)
            return;
        Qt.callLater(root.handleDragDone);
        root.dragging = 0;
        root.hideMagnifier();
        root.stopAutoScroll();
        if (!root.collapsed)
            root.showToolbar(true, false);
    }

    function handleDragDone() {
        root.handleDragged = false;
    }

    // A secondary click of a mouse or a touchpad, at a place of the editor (text_selection.dart:
    // 2891-2946)
    function secondaryClicked(position: point) {
        if (!root.styleControls)
            return;
        root.steering = true;
        const focused = root.editor.activeFocus;
        const at = root.positionAt(position.x, position.y);
        const platform = root.platform();
        let shown = true;
        if (platform === Theme.MacOS && root.input) {
            // a field of one line, as NSTextField: without the focus all its text, with the focus
            // a cursor stays, beside a selection the word there (native, measured on macOS
            // against NSTextField)
            if (!focused) {
                root.focusEditor();
                root.selectRange(0, root.length());
            } else if (!root.collapsed && (at < root.selectionStart() || at > root.selectionEnd())) {
                root.selectWordAt(at);
            }
        } else if (platform === Theme.IOS || platform === Theme.MacOS) {
            // the word, unless the place is in the selection of a text with the focus
            // (:2266-2280)
            if (!focused || at < root.selectionStart() || at > root.selectionEnd()) {
                root.focusEditor();
                root.selectWordAt(at);
            }
        } else {
            if (!focused) {
                root.focusEditor();
                root.cursorTo(at);
            }
            shown = !root.toolbarShowing;
        }
        root.pointer = position;
        root.showToolbar(shown, true);
        // a pointer shows no handles (text_field.dart:1418-1424)
        root.showing = false;
        root.steering = false;
    }

    // A press of the mouse's primary button in the editor, and its click: the toolbar goes at
    // the press on Linux, macOS and Windows, at the click elsewhere (:2461-2541, :2617-2641)
    function mousePressed() {
        if (!root.touchPlatform)
            root.showToolbar(false, false);
    }

    function mouseClicked() {
        root.showToolbar(false, false);
    }

    // What a button of the toolbar does (editable_text.dart:2766-2990)
    function trigger(action: string) {
        const platform = root.platform();
        root.steering = true;
        if (action === "cut") {
            root.input ? root.input.cut() : root.area.cut();
            root.showing = false;
            root.showToolbar(false, false);
            // editable_text.dart:2824
            root.clipboardStatus.update();
        } else if (action === "copy") {
            root.input ? root.input.copy() : root.area.copy();
            root.showToolbar(false, false);
            // editable_text.dart:2797
            root.clipboardStatus.update();
            // the cursor at the end on Android and Fuchsia, and its handle where there is one
            // (text_field.dart:1418-1444, selectable_text.dart:651-672)
            if (platform === Theme.Android || platform === Theme.Fuchsia) {
                root.cursorTo(root.selectionEnd());
                root.showing = root.showing && root.shouldShow(false);
            }
        } else if (action === "paste") {
            root.input ? root.input.paste() : root.area.paste();
            root.showing = false;
            root.showToolbar(false, false);
        } else if (action === "selectAll") {
            root.selectRange(0, root.length());
            if (!root.touchPlatform)
                root.showToolbar(false, false);
            else
            // handles where the toolbar was a finger's (text_field.dart:1418-1424)
            if (!root.atPointer)
                root.showing = root.shouldShow(false);
        } else if (action === "select") {
            // UIKit's Select of the system's menu (see menuActions): the word that ends or
            // starts at the cursor (selectWordAtCaret()); the handles as after Select all, and
            // the menu shows again with the selection's actions
            root.selectWordAtCaret(root.cursorPosition());
            if (!root.atPointer)
                root.showing = root.shouldShow(false);
        } else if (action === "share") {
            root.shareRequested(root.selectedText);
        }
        root.steering = false;
    }

    // Where the toolbar stands, in its host: the window, and the two anchors, at the top and the
    // bottom of the selection and in its middle, or at the place of a secondary click
    // (text_selection_toolbar_anchors.dart:10-64, editable_text.dart:3167-3227)
    function windowIn(host: Item, moved: real): rect {
        const overlay = root.editor.T.Overlay.overlay;
        if (!host || !overlay)
            return Qt.rect(0, 0, 0, 0);
        const corner = overlay.mapToItem(host, 0, 0);
        return Qt.rect(corner.x, corner.y, overlay.width, overlay.height);
    }

    function anchorIn(host: Item, below: bool, moved: real, text: string, start: int, end: int, cursor: rect): point {
        if (!host || !root.viewport)
            return Qt.point(0, 0);
        if (root.atPointer)
            return root.editor.mapToItem(host, root.pointer.x, root.pointer.y);
        const box = root.selectionBox();
        return root.viewport.mapToItem(host, box.x + box.width / 2, below ? box.y + box.height : box.y);
    }

    // The top of a position's line and its x, in the viewport, and the line
    function lineCorner(position: int): point {
        if (root.input)
            return Qt.point(root.input.positionToRectangle(position).x, 0);
        const box = root.area.positionToRectangle(position);
        return root.area.mapToItem(root.viewport, box.x, root.area.topPadding + root.lines.lineAt(box) * root.lineHeight);
    }

    function lineIndex(position: int): int {
        return root.input ? 0 : root.lines.lineAt(root.area.positionToRectangle(position));
    }

    // The selection's box in the viewport (getSelectionRect): from the top of the first selected
    // letter's box to the bottom of the last one's (the highlight's boxes, see placeOf()), the
    // whole width where it is on more than one line, within the editor's height; for a cursor
    // its line
    function selectionBox(): rect {
        const start = root.lineCorner(root.selectionStart());
        const end = root.lineCorner(root.selectionEnd());
        const startLine = root.lineIndex(root.selectionStart());
        const endLine = root.lineIndex(root.selectionEnd());
        const lastLine = root.input ? 0 : root.lines.lineCount - 1;
        const top = root.collapsed ? end.y : start.y + (startLine === 0 ? root.leading : root.leading / 2);
        const bottom = end.y + root.lineHeight + (!root.collapsed && endLine < lastLine ? root.leading / 2 : 0);
        const multiline = !root.collapsed && endLine !== startLine;
        const width = root.viewport.width;
        const left = multiline ? 0 : Math.max(0, Math.min(root.collapsed ? end.x : start.x, width));
        const right = multiline ? width : Math.max(0, Math.min(end.x, width));
        const height = root.viewport.height;
        const clampedTop = Math.max(0, Math.min(top, height));
        return Qt.rect(left, clampedTop, Math.max(0, right - left), Math.max(0, Math.min(bottom, height)) - clampedTop);
    }

    // Whether an end of the selection is in the editor's view (editable.dart:697-728), for the
    // toolbar's fade (text_selection.dart:425-432)
    function selectionInView(moved: real, start: int, end: int): bool {
        return root.placeOf(start, false, moved, "", Qt.rect(0, 0, 0, 0)).width > 0 || root.placeOf(end, true, moved, "", Qt.rect(0, 0, 0, 0)).width > 0;
    }

    // Escape (editable_text.dart:5642-5648): while the toolbar is there, it takes the toolbar and
    // nothing else
    function dismiss() {
        root.showToolbar(false, false);
    }

    // The Flickables around the editor, its own among them, while the toolbar is there
    property list<Flickable> scrollers
    readonly property bool scrolling: root.scrollers.some(flickable => flickable.moving)
    readonly property bool fadesOnScroll: root.platform() === Theme.Android || root.platform() === Theme.IOS

    onToolbarShowingChanged: {
        if (!root.toolbarShowing || !root.editor)
            return;
        const found = [];
        for (let item = root.editor.parent; item; item = item.parent) {
            const flickable = item as Flickable;
            if (flickable)
                found.push(flickable);
        }
        root.scrollers = found;
    }

    onScrollingChanged: {
        if (!root.fadesOnScroll)
            return;
        if (root.scrolling && root.toolbarShowing) {
            // it keeps the Flickables it watches, and the place of a secondary click
            root.scrollHidden = true;
            root.scrollStart = root.selectionStart();
            root.scrollEnd = root.selectionEnd();
            root.scrollText = root.input?.text ?? root.area?.text ?? "";
            root.toolbarShowing = false;
        } else if (!root.scrolling && root.scrollHidden) {
            Qt.callLater(root.afterScroll);
        }
    }

    // After the frame in which the scroll ended (editable_text.dart:4392-4422)
    function afterScroll() {
        if (!root.scrollHidden || root.scrolling)
            return;
        const same = root.scrollStart === root.selectionStart() && root.scrollEnd === root.selectionEnd() && root.scrollText === (root.input?.text ?? root.area?.text ?? "");
        if (!same) {
            root.showToolbar(false, false);
            return;
        }
        if (!root.selectionInView(root.moved, root.selectionStart(), root.selectionEnd()) || !root.boxInScrollers())
            return;
        const atPointer = root.atPointer;
        root.showToolbar(true, atPointer);
    }

    // _selectionInViewport (editable_text.dart:4443-4458): the selection's box overlaps every
    // Flickable around it
    function boxInScrollers(): bool {
        const box = root.selectionBox();
        for (let i = 0; i < root.scrollers.length; ++i) {
            const flickable = root.scrollers[i];
            const place = root.viewport.mapToItem(flickable, box.x, box.y);
            if (place.x > flickable.width || place.y > flickable.height || place.x + box.width < 0 || place.y + Math.max(box.height, 1) < 0)
                return false;
        }
        return true;
    }

    readonly property Component toolbarComponent: Component {
        TextSelectionToolbar {
            // above the handles (flutter: widgets/text_selection.dart:1654-1659)
            z: 10001
            // the field's theme: the overlay has the window's
            Theme.brightness: root.editor.Theme.brightness
            Theme.platform: root.editor.Theme.platform
            Theme.fontFamily: root.editor.Theme.fontFamily
            Theme.colorSchemeSeed: root.editor.Theme.colorSchemeSeed
            Theme.colorSchemeOverrides: root.editor.Theme.colorSchemeOverrides
            selectionOf: root.editor
            bounds: root.windowIn(parent, root.moved)
            anchorAbove: root.anchorIn(parent, false, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.selectionStart(), root.selectionEnd(), root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0))
            anchorBelow: root.anchorIn(parent, true, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.selectionStart(), root.selectionEnd(), root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0))
            labels: root.labels
            mirrored: root.mirrored
            inView: root.selectionInView(root.moved, root.input?.selectionStart ?? root.area?.selectionStart ?? 0, root.input?.selectionEnd ?? root.area?.selectionEnd ?? 0)

            onTriggered: index => root.trigger(root.actions[index])

            Shortcut {
                sequence: "Escape"
                onActivated: root.dismiss()
            }
        }
    }

    readonly property Component cupertinoToolbarComponent: Component {
        CupertinoTextSelectionToolbar {
            // above the handles (flutter: widgets/text_selection.dart:1654-1659)
            z: 10001
            // the field's theme: the overlay has the window's
            Theme.brightness: root.editor.Theme.brightness
            Theme.platform: root.editor.Theme.platform
            Theme.fontFamily: root.editor.Theme.fontFamily
            Theme.colorSchemeSeed: root.editor.Theme.colorSchemeSeed
            Theme.colorSchemeOverrides: root.editor.Theme.colorSchemeOverrides
            selectionOf: root.editor
            bounds: root.windowIn(parent, root.moved)
            anchorAbove: root.anchorIn(parent, false, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.selectionStart(), root.selectionEnd(), root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0))
            anchorBelow: root.anchorIn(parent, true, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.selectionStart(), root.selectionEnd(), root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0))
            labels: root.labels
            inView: root.selectionInView(root.moved, root.input?.selectionStart ?? root.area?.selectionStart ?? 0, root.input?.selectionEnd ?? root.area?.selectionEnd ?? 0)

            onTriggered: index => root.trigger(root.actions[index])

            Shortcut {
                sequence: "Escape"
                onActivated: root.dismiss()
            }
        }
    }

    readonly property Component cupertinoDesktopComponent: Component {
        CupertinoDesktopTextSelectionToolbar {
            z: 10001
            // the field's theme: the overlay has the window's
            Theme.brightness: root.editor.Theme.brightness
            Theme.platform: root.editor.Theme.platform
            Theme.fontFamily: root.editor.Theme.fontFamily
            Theme.colorSchemeSeed: root.editor.Theme.colorSchemeSeed
            Theme.colorSchemeOverrides: root.editor.Theme.colorSchemeOverrides
            selectionOf: root.editor
            bounds: root.windowIn(parent, root.moved)
            // at a secondary click its top left 1 right of the pointer (native, measured on macOS
            // against NSTextField)
            anchor: root.besidePointer(root.anchorIn(parent, false, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.selectionStart(), root.selectionEnd(), root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0)))
            labels: root.labels
            inView: root.selectionInView(root.moved, root.input?.selectionStart ?? root.area?.selectionStart ?? 0, root.input?.selectionEnd ?? root.area?.selectionEnd ?? 0)

            onTriggered: index => root.trigger(root.actions[index])

            Shortcut {
                sequence: "Escape"
                onActivated: root.dismiss()
            }
        }
    }

    function besidePointer(anchor: point): point {
        return root.atPointer ? Qt.point(anchor.x + 1, anchor.y) : anchor;
    }

    readonly property Component menuComponent: Component {
        DesktopTextSelectionToolbar {
            z: 10001
            // the field's theme: the overlay has the window's
            Theme.brightness: root.editor.Theme.brightness
            Theme.platform: root.editor.Theme.platform
            Theme.fontFamily: root.editor.Theme.fontFamily
            Theme.colorSchemeSeed: root.editor.Theme.colorSchemeSeed
            Theme.colorSchemeOverrides: root.editor.Theme.colorSchemeOverrides
            selectionOf: root.editor
            // Fuchsia's buttons are a finger's (adaptive_text_selection_toolbar.dart:267-281)
            touchButtons: root.touchPlatform
            bounds: root.windowIn(parent, root.moved)
            anchor: root.anchorIn(parent, false, root.moved, root.input?.displayText ?? root.area?.text ?? "", root.selectionStart(), root.selectionEnd(), root.input?.cursorRectangle ?? root.area?.cursorRectangle ?? Qt.rect(0, 0, 0, 0))
            labels: root.labels
            mirrored: root.mirrored
            inView: root.selectionInView(root.moved, root.input?.selectionStart ?? root.area?.selectionStart ?? 0, root.input?.selectionEnd ?? root.area?.selectionEnd ?? 0)

            onTriggered: index => root.trigger(root.actions[index])

            Shortcut {
                sequence: "Escape"
                onActivated: root.dismiss()
            }
        }
    }

    readonly property Connections inputWatch: Connections {
        function onSelectionStartChanged() {
            root.changed();
        }

        function onSelectionEndChanged() {
            root.changed();
        }

        function onCursorPositionChanged() {
            root.changed();
        }

        function onTextChanged() {
            root.changed();
        }

        function onActiveFocusChanged() {
            root.focusChanged();
        }

        target: root.input
    }

    readonly property Connections areaWatch: Connections {
        function onSelectionStartChanged() {
            root.changed();
        }

        function onSelectionEndChanged() {
            root.changed();
        }

        function onCursorPositionChanged() {
            root.changed();
        }

        function onTextChanged() {
            root.changed();
        }

        function onActiveFocusChanged() {
            root.focusChanged();
        }

        target: root.area
    }

    function focusChanged() {
        if (!root.focused) {
            root.showing = false;
            root.showToolbar(false, false);
        }
    }

    // A change that is not ours: the keyboard's, or an app's (see above). It takes the toolbar
    // away too, and one that a scroll put away does not come back (editable_text.dart:4379-4385).
    function changed() {
        if (!root.steering) {
            root.showing = false;
            root.showToolbar(false, false);
        }
    }

    readonly property Component startComponent: Component {
        TextSelectionHandle {
            z: 10000
            selectionOf: root.editor
            // the start is the left one in a layout from left to right, a collapsed one when
            // the selection is empty (text_selection.dart:552-565, :1043-1056)
            type: root.collapsed ? TextSelectionHandle.Collapsed : root.mirrored ? TextSelectionHandle.Right : TextSelectionHandle.Left
            color: root.handleColor
            cupertino: root.cupertino
            lineHeight: root.lineHeight
            hitBottom: root.fieldBottomIn(parent, root.moved)
            point: root.pointIn(parent, root.startPlace, root.moved)
            inView: root.startPlace.width > 0
            // iOS's collapsed handle (flutter: widgets/text_selection.dart:2103-2108)
            eagerDrag: root.collapsed && root.cupertino

            onDragStarted: scenePosition => root.dragStarted(true, scenePosition)
            onDragMoved: scenePosition => root.dragMoved(true, scenePosition)
            onDragEnded: root.dragEnded()
            onTapped: root.handleTapped()
        }
    }

    readonly property Component endComponent: Component {
        TextSelectionHandle {
            z: 10000
            selectionOf: root.editor
            type: root.collapsed ? TextSelectionHandle.Collapsed : root.mirrored ? TextSelectionHandle.Left : TextSelectionHandle.Right
            color: root.handleColor
            cupertino: root.cupertino
            lineHeight: root.lineHeight
            hitBottom: root.fieldBottomIn(parent, root.moved)
            point: root.pointIn(parent, root.endPlace, root.moved)
            inView: root.endPlace.width > 0
            eagerDrag: root.collapsed && root.cupertino

            onDragStarted: scenePosition => root.dragStarted(false, scenePosition)
            onDragMoved: scenePosition => root.dragMoved(false, scenePosition)
            onDragEnded: root.dragEnded()
            onTapped: root.handleTapped()
        }
    }

    // The magnifier while it is there, on Android and iOS (see above): a TextMagnifier, a
    // CupertinoTextMagnifier, or null while a tool's loupe shows
    property Item magnifier: null
    // A CupertinoTextMagnifier that is still going after hideMagnifier(), the last one: it lies
    // in the window's root item and goes with this text, and so with its field
    property Item goingMagnifier: null
    // The tool whose loupe shows (see above), while it shows: the one that began it is the one
    // that moves and ends it, whatever the text's tool is by then.
    // var: the tool is called by name, whatever its type (Theme)
    property var shownLoupe: null
    readonly property bool loupeShown: root.shownLoupe !== null
    // Whether the tool's loupe follows the caret's line instead of the finger, for a long
    // press and a handle's drag alike (see showCupertinoMagnifier()): native (decision 0024)
    readonly property bool loupeTracksCaret: true
    readonly property bool magnifies: {
        const platform = root.editor?.Theme.platform ?? Theme.Android;
        return root.styleControls && (platform === Theme.Android || platform === Theme.IOS);
    }

    onMagnifiesChanged: {
        if (!root.magnifies)
            root.hideMagnifier();
    }

    // Shows the magnifier for a finger at a place of the scene and a position of the text, or
    // moves it there (SelectionOverlay.showMagnifier() and updateMagnifier(), text_selection.dart:
    // 1164-1204, :1893-1909), with what the source's MagnifierInfo has (:660-697), in the
    // overlay: the finger; the middle of the position's line; its first and last letter; the
    // part of the field the text shows in, as the source's editable has it
    function showMagnifier(scenePosition: point, position: int) {
        if (!root.magnifies || !root.viewport)
            return;
        const overlay = root.editor.T.Overlay.overlay;
        if (!overlay)
            return;
        if (root.cupertino) {
            root.showCupertinoMagnifier(overlay, scenePosition, position);
            return;
        }
        if (root.magnifier === null) {
            root.showToolbar(false, false);
            root.magnifier = magnifierComponent.createObject(overlay) as TextMagnifier;
            if (root.magnifier === null)
                return;
        }
        const corner = root.lineCorner(position);
        const middle = root.viewport.mapToItem(overlay, corner.x, corner.y + root.lineHeight / 2);
        const ends = root.lineEnds(position);
        const first = root.viewport.mapToItem(overlay, Math.min(ends.x, ends.y), 0);
        const last = root.viewport.mapToItem(overlay, Math.max(ends.x, ends.y), 0);
        const field = root.viewport.mapToItem(overlay, 0, 0);
        (root.magnifier as TextMagnifier)?.place(overlay.mapFromItem(null, scenePosition.x, scenePosition.y), middle.y, first.x, last.x, Qt.rect(field.x, field.y, root.viewport.width, root.viewport.height), Qt.rect(0, 0, overlay.width, overlay.height));
    }

    // On iOS: the tool's loupe, else CupertinoTextMagnifier in the window's root item, above
    // the overlay, with the line's middle (see above)
    function showCupertinoMagnifier(overlay: Item, scenePosition: point, position: int) {
        const corner = root.lineCorner(position);
        if (root.loupeShown || (root.magnifier === null && root.loupeSupported())) {
            // the caret of iOS at the position: 2 higher than the line, 2 pixels of the screen
            // before it (rendering/editable.dart:2325, TextFieldCursor.qml)
            // in the editor's coordinates, as the tool's begin() and move() take them
            const caret = root.viewport.mapToItem(root.editor, root.loupeCaretX(corner.x, scenePosition, position) + root.caretShift(corner.x), corner.y - 1);
            // never empty: UIKit tracks the caret only with one (the toolkit's docs/text.md)
            const caretRect = Qt.rect(caret.x, caret.y, Math.max(1, root.cursorWidth), root.lineHeight + 2);
            const finger = root.editor.mapFromItem(null, scenePosition.x, scenePosition.y);
            if (root.loupeShown) {
                // it stays on the line of the caret, the cursor or the dragged end, and goes
                // with it line by line, as iOS's own loupe does (native, decision 0024):
                // UIKit places it by the caret where it tracks the caret
                // (UITextLoupeSession, trackingCaret), the finger only telling it of the touch
                root.shownLoupe.move(finger, caretRect, root.loupeTracksCaret);
                return;
            }
            root.showToolbar(false, false);
            // a tool that declines leaves it to the magnifier
            const loupe = root.loupe();
            if (loupe.begin(root.editor, finger, caretRect, root.loupeTracksCaret) === true) {
                root.shownLoupe = loupe;
                return;
            }
        }
        const top = overlay.parent;
        if (!top)
            return;
        if (root.magnifier === null) {
            root.showToolbar(false, false);
            root.magnifier = cupertinoMagnifierComponent.createObject(top) as Item;
            if (root.magnifier === null)
                return;
        }
        const middle = root.viewport.mapToItem(top, corner.x, corner.y + root.lineHeight / 2);
        (root.magnifier as CupertinoTextMagnifier)?.place(top.mapFromItem(null, scenePosition.x, scenePosition.y), middle.y, Qt.rect(0, 0, top.width, top.height));
    }

    // The caret's x for the loupe: past the end of its line a long press's caret stands at the
    // finger's x, in the loupe (native, measured on iOS against UITextView); Qt's cursor stays
    // at the end
    function loupeCaretX(x: real, scenePosition: point, position: int): real {
        if (!root.holding || root.heldWords || position !== root.cursorPosition())
            return x;
        const atEnd = position === root.length() || root.lineIndex(position + 1) !== root.lineIndex(position);
        const finger = root.viewport.mapFromItem(null, scenePosition.x, scenePosition.y).x;
        return atEnd && finger > x ? Math.min(finger, root.viewport.width) : x;
    }

    // The tool that shows the loupe of this text now, or null, asked as it is now (see
    // systemMenu())
    function loupe(): var {
        if (!root.styleControls || root.materialLook)
            return null;
        return root.editor.Theme.platform === Theme.IOS ? root.editor.Theme.selectionLoupe ?? null : null;
    }

    function loupeSupported(): bool {
        const loupe = root.loupe();
        return loupe !== null && loupe.supported === true;
    }

    // It goes at once, as the source removes its overlay entry (text_selection.dart:1211-1220):
    // destroy() deletes the item only when the event loop comes round again, and what draws
    // the window meanwhile, a picture taken by a program that only processes events among them,
    // would still show it
    function hideMagnifier() {
        const loupe = root.shownLoupe;
        if (loupe !== null) {
            root.shownLoupe = null;
            loupe.end();
        }
        if (root.magnifier === null)
            return;
        const cupertino = root.magnifier as CupertinoTextMagnifier;
        if (cupertino) {
            // it goes the way it came, and then away (flutter: widgets/magnifier.dart,
            // MagnifierController.hide)
            cupertino.gone.connect(() => cupertino.destroy());
            // one that is still going goes at once
            if (root.goingMagnifier !== null) {
                root.goingMagnifier.visible = false;
                root.goingMagnifier.destroy();
            }
            root.goingMagnifier = cupertino;
            cupertino.hide();
        } else {
            root.magnifier.visible = false;
            root.magnifier.destroy();
        }
        root.magnifier = null;
    }

    // What CupertinoTextMagnifier shows: the window root's items but itself, in their order
    function cupertinoSources(top: Item): list<Item> {
        const sources = [];
        for (let i = 0; i < top.children.length; ++i) {
            const child = top.children[i];
            if (!(child instanceof CupertinoTextMagnifier) && child.visible)
                sources.push(child);
        }
        return sources;
    }

    // The x of the carets at the start and at the end of a position's line, in the viewport:
    // before its first letter and after its last one (text_selection.dart:660-676). The end of
    // a line that wraps is the start of the next one for the editor, so it is the layout's
    // (EditorLines).
    function lineEnds(position: int): point {
        if (root.input)
            return Qt.point(root.lineCorner(0).x, root.lineCorner(root.input.length).x);
        const start = root.lineCorner(root.lines.lineStart(position)).x;
        return Qt.point(start, start + root.lines.lineExtent(position));
    }

    // What the magnifier shows: the item at the top of the window, or the open popup, that holds
    // the text; neither holds the magnifier, the window's item not the handles either
    function captured(): Item {
        const overlay = root.editor.T.Overlay.overlay;
        let item = root.editor;
        while (item.parent && item.parent !== overlay && item.parent !== overlay?.parent)
            item = item.parent;
        return item;
    }

    readonly property Component cupertinoMagnifierComponent: Component {
        CupertinoTextMagnifier {
            // above the overlay and all in it (see above)
            z: 1000000
            sources: parent ? root.cupertinoSources(parent) : []
            backdrop: root.editor.Window.window?.color ?? "transparent"
            // CupertinoTheme's primaryColor, the theme's primary (material_ui: theme_data.dart:
            // 3155-3157; cupertino_ui: magnifier.dart:222)
            borderColor: root.color
        }
    }

    readonly property Component magnifierComponent: Component {
        TextMagnifier {
            // below the handles (see above)
            z: 9999
            source: root.captured()
            backdrop: root.editor.Window.window?.color ?? "transparent"
        }
    }

    // The field's direction (editable's textDirection), and its primary
    readonly property bool mirrored: root.editor?.LayoutMirroring.enabled ?? false
    readonly property color color: root.editor?.Theme.colorScheme.primary ?? "transparent"
    // The handles' color: primary; on iOS the cursor's, as UIKit tints the handles and the
    // caret alike (native, measured on iOS against UITextView), where the source's are
    // CupertinoColors.systemBlue by the brightness, which its Material theme leaves
    // CupertinoTheme's selectionHandleColor at (material_ui: theme_data.dart:3133-3146;
    // cupertino_ui: theme.dart:23-35, :271, colors.dart:135-141)
    readonly property color handleColor: root.cupertino ? root.cursorColor : root.color

    Component.onDestruction: {
        root.startHandle?.destroy();
        root.endHandle?.destroy();
        root.toolbar?.destroy();
        root.magnifier?.destroy();
        if (root.goingMagnifier !== null) {
            root.goingMagnifier.visible = false;
            root.goingMagnifier.destroy();
        }
        root.shownLoupe?.end();
        root.closeSystemMenu();
        root.floatingCursorItem?.destroy();
        root.longPressDrag.stop();
    }
}
