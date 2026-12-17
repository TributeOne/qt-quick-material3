// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): when its TextField and SelectableText show the handles of
// a selection (text_field.dart, selectable_text.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the gestures of a text and the drags of its handles
// (widgets/text_selection.dart), where the handles stand (rendering/editable.dart).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The handles of a selection with Theme.StyleControls: the inside of TextField,
// MultilineTextField and SelectableText, and not for apps. The control hands its taps and long
// presses of a finger or a stylus here (tapped(), longPressed()), and tells where its text is.
//
// Short references below: widgets/text_selection.dart and rendering/editable.dart of the
// framework, text_field.dart and selectable_text.dart of material_ui.
//
// When. Only on Android, Fuchsia and iOS, the platforms with handles in the source (iOS with the
// Material ones, decision 0023), only for a finger or a stylus, which is what the control's
// handler takes (text_selection.dart:2481-2483). The handles show after a tap, a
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
QtObject {
    id: root

    // The text: one of the two, by its kind
    property T.TextField input: null
    property T.TextArea area: null
    // What a TextArea's lines are (null for input)
    property EditorLines lines: null
    // The part of the field the text shows in. Points are counted from its corner.
    property Item viewport: null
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

    // What the gestures of the control are for: the style's controls on a platform with handles
    readonly property Item editor: root.input ?? root.area
    readonly property bool gestures: {
        if (!root.editor || !root.editor.enabled)
            return false;
        const platform = root.editor.Theme.platform;
        return root.editor.Theme.selectionControls === Theme.StyleControls && (platform === Theme.Android || platform === Theme.Fuchsia || platform === Theme.IOS);
    }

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
        value: root.gestures && root.focused && (root.dragging === 1 || (root.showing && (!root.collapsed || (root.dragging !== 2 && root.collapsedHandle && !root.readOnly))))
        when: !root.steering
        restoreMode: Binding.RestoreNone
    }
    readonly property Binding endShownBinding: Binding {
        target: root
        property: "endShown"
        // the handle that is dragged stays, also over an empty selection (:1809-1818)
        value: root.gestures && root.focused && (root.dragging === 2 || (root.showing && !root.collapsed))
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

    // Read for the bindings: mapToItem() does not tell when an item in between moves or scrolls
    readonly property real moved: {
        let sum = 0;
        if (root.viewport)
            sum += root.viewport.x + root.viewport.y + root.viewport.width + root.viewport.height;
        for (let item = root.editor; item; item = item.parent)
            sum += item.x + item.y;
        return sum;
    }

    property TextSelectionHandle startHandle: null
    property TextSelectionHandle endHandle: null

    onStartShownChanged: root.startHandle = root.renew(root.startHandle, root.startShown, true)
    onEndShownChanged: root.endHandle = root.renew(root.endHandle, root.endShown, false)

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

    // The nearer edge of the word at a position (editable.dart:2189-2202)
    function wordEdgeOf(position: int): int {
        if (position >= root.length())
            return root.length();
        root.selectWordAt(position);
        const start = root.selectionStart();
        return position <= start ? start : root.selectionEnd();
    }

    function focusEditor() {
        if (!root.editor.activeFocus)
            root.editor.forceActiveFocus(Qt.MouseFocusReason);
        // requestKeyboard (flutter: widgets/editable_text.dart:4510-4520)
        if (!root.readOnly)
            InputMethod.show();
    }

    // A tap of a finger or a stylus, at a place of the editor, as the control's TapHandler counts
    // it. Qt does its own with the release after this: it gives the focus and puts the cursor at
    // the place (Qt 6.11.3: qquicktextinput.cpp:1642-1654, qquicktextcontrol.cpp:1206-1207). So
    // what the source does is done after Qt, before the next frame (Qt.callLater), and the
    // handles stay where they were until then.
    function tapped(position: point, count: int) {
        if (!root.gestures)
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
        if (root.tapCount === 2) {
            // text_selection.dart:2953-2960
            root.selectWordAt(position);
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
        } else if (root.readOnly) {
            // Qt leaves a text that cannot be edited as it was (qquicktextcontrol.cpp:1206); the
            // source puts the cursor there (text_selection.dart:2633-2648)
            root.cursorTo(position);
        }
        root.showing = root.shouldShow(false);
        root.steering = false;
    }

    // A long press of a finger or a stylus (text_selection.dart:2748-2793), while the finger is
    // still down. A release within Application.styleHints.mousePressAndHoldInterval still reaches
    // Qt, which puts the cursor at the place then (Qt 6.11.3: qquickpresshandler.cpp:65-82,
    // qquicktextinput.cpp:1642-1647); what was done here is done again after it (released()).
    function longPressed(position: point) {
        if (!root.gestures)
            return;
        root.steering = true;
        const editable = root.editor.activeFocus && !root.readOnly;
        root.focusEditor();
        const at = root.positionAt(position.x, position.y);
        if (root.platform() === Theme.IOS && editable)
            root.cursorTo(at);
        else
            root.selectWordAt(at);
        root.heldStart = root.selectionStart();
        root.heldEnd = root.selectionEnd();
        root.holding = true;
        root.showing = root.shouldShow(true);
        root.steering = false;
    }

    // The finger of a long press is up, or was taken from the control
    function released() {
        if (!root.holding)
            return;
        root.holding = false;
        root.steering = true;
        Qt.callLater(root.afterRelease);
    }

    function afterRelease() {
        if (!root.editor || !root.steering)
            return;
        root.selectRange(root.heldStart, root.heldEnd);
        root.steering = false;
    }

    // Where a handle stands in the scene
    function sceneBottom(place: rect): real {
        return root.viewport.mapToItem(null, place.x, place.y).y;
    }

    function dragStarted(start: bool, scenePosition: point) {
        root.dragging = start ? 1 : 2;
        root.dragPosition = scenePosition.y;
        const place = start ? root.startPlace : root.endPlace;
        // the middle of the line the handle points to (text_selection.dart:724-731)
        root.dragTarget = root.sceneBottom(place) - root.lineHeight / 2 - scenePosition.y;
        root.dragStartStart = root.selectionStart();
        root.dragStartEnd = root.selectionEnd();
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
        if (!root.editor || root.lineHeight <= 0)
            return;
        root.dragPosition = root.handleY(scenePosition.y, root.dragPosition);
        const target = root.editor.mapFromItem(null, scenePosition.x, root.dragPosition + root.dragTarget);
        const position = root.positionAt(target.x, target.y);
        root.steering = true;
        if (root.platform() === Theme.IOS) {
            // the dragged handle becomes the extent, also past the other end
            if (root.dragStartStart === root.dragStartEnd)
                root.cursorTo(position);
            else
                root.selectRange(start ? root.dragStartEnd : root.dragStartStart, position);
        } else if (root.collapsed) {
            root.cursorTo(position);
        } else if (start) {
            if (position < root.selectionEnd())
                root.selectRange(position, root.selectionEnd());
        } else if (position > root.selectionStart()) {
            root.selectRange(root.selectionStart(), position);
        }
        // a drag keeps the handles (cause drag, text_field.dart:1418-1444)
        root.showing = root.shouldShow(false);
        root.steering = false;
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
        if (!root.focused)
            root.showing = false;
    }

    // A change that is not ours: the keyboard's, or an app's (see above)
    function changed() {
        if (!root.steering)
            root.showing = false;
    }

    readonly property Component startComponent: Component {
        TextSelectionHandle {
            z: 10000
            selectionOf: root.editor
            // the start is the left one in a layout from left to right, a collapsed one when
            // the selection is empty (text_selection.dart:552-565, :1043-1056)
            type: root.collapsed ? TextSelectionHandle.Collapsed : root.mirrored ? TextSelectionHandle.Right : TextSelectionHandle.Left
            color: root.color
            point: root.pointIn(parent, root.startPlace, root.moved)
            inView: root.startPlace.width > 0
            // iOS's collapsed handle (flutter: widgets/text_selection.dart:2103-2108)
            eagerDrag: root.collapsed && root.editor.Theme.platform === Theme.IOS

            onDragStarted: scenePosition => root.dragStarted(true, scenePosition)
            onDragMoved: scenePosition => root.dragMoved(true, scenePosition)
            onDragEnded: root.dragging = 0
        }
    }

    readonly property Component endComponent: Component {
        TextSelectionHandle {
            z: 10000
            selectionOf: root.editor
            type: root.collapsed ? TextSelectionHandle.Collapsed : root.mirrored ? TextSelectionHandle.Left : TextSelectionHandle.Right
            color: root.color
            point: root.pointIn(parent, root.endPlace, root.moved)
            inView: root.endPlace.width > 0
            eagerDrag: root.collapsed && root.editor.Theme.platform === Theme.IOS

            onDragStarted: scenePosition => root.dragStarted(false, scenePosition)
            onDragMoved: scenePosition => root.dragMoved(false, scenePosition)
            onDragEnded: root.dragging = 0
        }
    }

    // The field's direction (editable's textDirection), and its primary
    readonly property bool mirrored: root.editor?.LayoutMirroring.enabled ?? false
    readonly property color color: root.editor?.Theme.colorScheme.primary ?? "transparent"

    Component.onDestruction: {
        root.startHandle?.destroy();
        root.endHandle?.destroy();
    }
}
