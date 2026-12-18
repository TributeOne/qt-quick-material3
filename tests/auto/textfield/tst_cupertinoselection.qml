// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The selection on iOS with Theme.StyleControls (decision 0024): cupertino_ui's handles
// (text_selection.dart), its magnifier (magnifier.dart) and its toolbar
// (text_selection_toolbar.dart), and the hooks through which a tool shows the system's loupe and
// edit menu instead (Theme.selectionLoupe, Theme.selectionMenu).
TestCase {
    id: testCase

    readonly property string words: "alpha beta gamma delta"
    // cupertino_ui: magnifier.dart:316, :322
    readonly property size lensSize: Qt.size(80, 47.5)
    // the knob of a handle across: native, measured on iOS against UITextView
    readonly property real knob: 16.7

    property bool activationLost: false

    name: "CupertinoSelection"

    // room for the fields and the toolbar above them
    width: 400
    height: 400

    function init() {
        // a tap of the test before is no first tap of a double one
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createStage(): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.IOS;
        stage.Theme.selectionControls = Theme.StyleControls;
        stage.Theme.brightness = Theme.Light;
        return stage;
    }

    // The place of a position at the bottom of its line, and in its middle, in the scene
    function bottomOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return input.mapToItem(null, field.positionToRectangle(position).x, input.height);
    }

    function sceneOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return input.mapToItem(null, field.positionToRectangle(position).x, input.height / 2);
    }

    function middleOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return Qt.point(input.x + field.positionToRectangle(position).x + 1, input.y + input.height / 2);
    }

    function tap(item: Item, x: real, y: real) {
        const touch = touchEvent(item);
        touch.press(0, item, x, y).commit();
        touch.release(0, item, x, y).commit();
        testCase.skipIfActivationLost();
        wait(0);
    }

    function doubleTap(item: Item, x: real, y: real) {
        testCase.tap(item, x, y);
        wait(50);
        testCase.tap(item, x, y);
    }

    function press(x: real, y: real) {
        const root = testCase.Window.window.contentItem;
        touchEvent(root).press(0, root, x, y).commit();
        wait(0);
    }

    function moveTo(x: real, y: real) {
        const root = testCase.Window.window.contentItem;
        touchEvent(root).move(0, root, x, y).commit();
        wait(10);
    }

    function moveAlong(from: point, to: point) {
        for (let i = 1; i <= 10; ++i)
            testCase.moveTo(from.x + (to.x - from.x) * i / 10, from.y + (to.y - from.y) * i / 10);
    }

    function lift(x: real, y: real) {
        const root = testCase.Window.window.contentItem;
        touchEvent(root).release(0, root, x, y).commit();
        testCase.skipIfActivationLost();
        wait(0);
    }

    // A long press at a position of a field, held: kLongPressTimeout is 500 ms
    function holdAt(field: TextField, position: int): point {
        const place = testCase.sceneOf(field, position);
        const at = Qt.point(place.x + 1, place.y);
        testCase.press(at.x, at.y);
        wait(700);
        return at;
    }

    function selectBeta(field: TextField) {
        const word = testCase.middleOf(field, 8);
        testCase.doubleTap(field, word.x, word.y);
        compare(field.selectedText, "beta");
    }

    function magnifierOf(field: TextField): CupertinoTextMagnifier {
        return field.selectionHandles.magnifier as CupertinoTextMagnifier;
    }

    function toolbarOf(field: TextField): CupertinoTextSelectionToolbar {
        return field.selectionHandles.toolbar as CupertinoTextSelectionToolbar;
    }

    function sceneRect(item: Item): rect {
        const corner = item.mapToItem(null, 0, 0);
        return Qt.rect(corner.x, corner.y, item.width, item.height);
    }

    function sameColor(a: color, b: color): bool {
        return Qt.colorEqual(a, b);
    }

    // cupertino_ui's handles: 12 wide and the line and 10.5 high, the start's ball above its
    // line's top, the end hanging from its line's top; the square that takes the finger 48 wide
    // and at least 48 high around it (text_selection.dart:17-19, :75-80, :132-180; flutter:
    // widgets/text_selection.dart:2084-2097). In the cursor's color, the field's primary, in
    // either brightness and with a cursor of the app's color (native, measured on iOS against
    // UITextView; the source's are systemBlue)
    function test_handles() {
        const stage = createStage();
        const field = stage.field;
        testCase.selectBeta(field);
        const lineHeight = field.selectionHandles.lineHeight;
        const start = field.startHandleItem;
        const end = field.endHandleItem;
        verify(start);
        verify(end);
        const startBox = testCase.sceneRect(start);
        const endBox = testCase.sceneRect(end);
        // the knob of iOS: 16.7 across (native, measured on iOS against UITextView)
        fuzzyCompare(startBox.width, testCase.knob, 0.001);
        // native, measured on iOS against UITextView: the start's knob's middle 5 above the
        // line, its bar to the line's bottom; the end's bar from 1 above the line, its knob's
        // middle 5.7 below
        const startPoint = testCase.bottomOf(field, 6);
        const endPoint = testCase.bottomOf(field, 10);
        fuzzyCompare(startBox.x, startPoint.x - testCase.knob / 2, 0.01);
        fuzzyCompare(startBox.y + startBox.height, startPoint.y, 0.01);
        fuzzyCompare(startBox.y + testCase.knob / 2, startPoint.y - lineHeight - 5, 0.01);
        fuzzyCompare(endBox.x, endPoint.x - testCase.knob / 2, 0.01);
        fuzzyCompare(endBox.y, endPoint.y - lineHeight - 1, 0.01);
        fuzzyCompare(endBox.y + endBox.height - testCase.knob / 2, endPoint.y + 5.7, 0.01);

        verify(testCase.sameColor(field.selectionHandles.handleColor, field.Theme.colorScheme.primary), field.selectionHandles.handleColor);
        verify(testCase.sameColor(field.selectionHandles.startHandle.color, field.Theme.colorScheme.primary), field.selectionHandles.startHandle.color);
        // 26 to either side of the knob's middle (native)
        const square = start.parent;
        fuzzyCompare(square.width, 52, 0.001);
        fuzzyCompare(square.height, Math.max(48, startBox.height), 0.001);
        stage.Theme.brightness = Theme.Dark;
        verify(testCase.sameColor(field.selectionHandles.handleColor, field.Theme.colorScheme.primary), field.selectionHandles.handleColor);
        field.cursorColor = "#b5651d";
        verify(testCase.sameColor(field.selectionHandles.handleColor, "#b5651d"), field.selectionHandles.handleColor);
        verify(testCase.sameColor(field.selectionHandles.endHandle.color, "#b5651d"), field.selectionHandles.endHandle.color);
    }

    // A press on a drawn handle begins its drag at once, with the magnifier, and its release
    // without a move ends it and shows the toolbar (cupertino: text_selection.dart:119;
    // flutter: gestures/arena.dart:251-255, gestures/monodrag.dart:738-745,
    // widgets/text_selection.dart:1019-1041)
    function test_pressOnTheHandleBeginsTheDrag() {
        const stage = createStage();
        const field = stage.field;
        testCase.selectBeta(field);
        const box = testCase.sceneRect(field.endHandleItem);
        const at = Qt.point(box.x + box.width / 2, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        verify(testCase.magnifierOf(field), "the drag began with the press");
        // the knob is not drawn while its handle is dragged, the bar is (native)
        verify(!testCase.knobOf(field.endHandleItem).visible);
        verify(testCase.barOf(field.endHandleItem).visible);
        testCase.lift(at.x, at.y);
        tryCompare(field.selectionHandles, "magnifier", null, 500);
        verify(testCase.knobOf(field.endHandleItem).visible);
        tryVerify(() => testCase.toolbarOf(field) !== null, 500);
        compare(field.selectedText, "beta");
    }

    // The drawing of a handle of iOS: the knob and the bar, in its turned item
    function knobOf(handle: Item): Item {
        return handle.children[1].children[0];
    }

    function barOf(handle: Item): Item {
        return handle.children[1].children[1];
    }

    // The area that takes the finger: 26 to the side of the knob's middle, 37 below the end's
    // knob in a text of several lines (34 yes, 40 no measured; the middle taken), and not below a field of one line, but for the knob
    // itself, which reaches below this field (native, measured on iOS against UITextView;
    // the source's square is 48 around the handle)
    function test_hitArea_data(): list<var> {
        return [
            {
                "tag": "25 to the side",
                "multiline": false,
                "dx": 25,
                "dy": 0,
                "takes": true
            },
            {
                "tag": "10 below in a field of one line",
                "multiline": false,
                "dx": 0,
                "dy": 10,
                "takes": false
            },
            {
                "tag": "27 below in several lines",
                "multiline": true,
                "dx": 0,
                "dy": 27,
                "takes": true
            },
            {
                "tag": "10 below in a field of one line with a supporting text",
                "multiline": false,
                "helper": true,
                "dx": 0,
                "dy": 10,
                "takes": false
            },
            {
                "tag": "36 below in several lines",
                "multiline": true,
                "dx": 0,
                "dy": 36,
                "takes": true
            },
            {
                "tag": "38 below in several lines",
                "multiline": true,
                "dx": 0,
                "dy": 38,
                "takes": false
            }
        ];
    }

    function test_hitArea(row: var) {
        const stage = createStage();
        const handles = row.multiline ? stage.lines.selectionHandles : stage.field.selectionHandles;
        if (row.multiline) {
            const edit = stage.lines.editor;
            const box = edit.positionToRectangle(8);
            testCase.doubleTap(edit, box.x + 1, box.y + box.height / 2);
            compare(edit.selectedText, "beta");
        } else {
            if (row.helper ?? false)
                stage.field.helperText = "Supporting text";
            testCase.selectBeta(stage.field);
        }
        const handle = handles.endHandle;
        verify(handle);
        const drawn = handle.handleItem;
        // the end's knob is at the bottom of its turned handle
        const knob = drawn.mapToItem(null, drawn.width / 2, drawn.height - testCase.knob / 2);
        const at = Qt.point(knob.x + row.dx, knob.y + row.dy);
        const square = handle.mapFromItem(null, at);
        compare(handle.contains(square), row.takes);
    }

    // A tap on a drawn handle does not turn the toolbar off: iOS's handles take no taps
    // (cupertino: text_selection.dart:119)
    function test_handleTakesNoTap() {
        const stage = createStage();
        const field = stage.field;
        testCase.selectBeta(field);
        verify(testCase.toolbarOf(field));
        const box = testCase.sceneRect(field.endHandleItem);
        testCase.press(box.x + box.width / 2, box.y + box.height / 2);
        testCase.lift(box.x + box.width / 2, box.y + box.height / 2);
        wait(0);
        verify(field.endHandleItem);
        verify(testCase.toolbarOf(field));
    }

    // A collapsed handle is drawn as nothing and still takes a drag from its square
    // (cupertino: text_selection.dart:147-150; flutter: widgets/text_selection.dart:2103-2108)
    function test_collapsedHandle() {
        const stage = createStage();
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        const handle = field.startHandleItem;
        verify(handle);
        for (let i = 0; i < handle.children.length; ++i)
            verify(!handle.children[i].visible, "drawn: " + handle.children[i]);
        const box = testCase.sceneRect(handle);
        const from = Qt.point(box.x + box.width / 2, box.y + box.height / 2);
        const to = testCase.sceneOf(field, 16);
        testCase.press(from.x, from.y);
        testCase.moveAlong(from, Qt.point(to.x, from.y));
        testCase.lift(to.x, from.y);
        compare(field.cursorPosition, 16);
    }

    // The magnifier: 80 by 47.5 on the finger's x, its line's middle 73.5 below its top and
    // what it shows centered there, the theme's primary as its border; a finger more than 48
    // below the line hides it (magnifier.dart:148-209, :222, :316-322)
    function test_magnifier() {
        const stage = createStage();
        const field = stage.field;
        stage.other.forceActiveFocus();
        const at = testCase.holdAt(field, 8);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        verify(testCase.sameColor(magnifier.borderColor, field.Theme.colorScheme.primary));
        // in 150 ms it is all there
        tryCompare(magnifier, "progress", 1, 1000);
        const lens = testCase.sceneRect(magnifier.lensItem);
        fuzzyCompare(lens.width, testCase.lensSize.width, 0.001);
        fuzzyCompare(lens.height, testCase.lensSize.height, 0.001);
        const line = testCase.sceneOf(field, 8);
        // the touch of a test lands on a whole pixel
        fuzzyCompare(lens.x + lens.width / 2, at.x, 0.5);
        fuzzyCompare(lens.y, line.y - 73.5, 0.01);
        const focal = magnifier.parent.mapToItem(null, magnifier.focalPoint);
        fuzzyCompare(focal.y, line.y, 0.01);
        fuzzyCompare(focal.x, lens.x + lens.width / 2, 0.01);
        // a little below the line it follows with a tenth of the way
        testCase.moveTo(at.x, line.y + 20);
        tryCompare(magnifier, "y", magnifier.targetY, 500);
        fuzzyCompare(testCase.sceneRect(magnifier.lensItem).y, line.y + 2 - 73.5, 0.01);
        fuzzyCompare(magnifier.parent.mapToItem(null, magnifier.focalPoint).y, line.y, 0.01);
        // further than 48 below the line it goes
        testCase.moveTo(at.x, line.y + 60);
        verify(!magnifier.shown);
        tryCompare(magnifier, "progress", 0, 1000);
        testCase.moveTo(at.x, line.y + 20);
        verify(magnifier.shown);
        testCase.lift(at.x, line.y + 20);
        compare(field.selectionHandles.magnifier, null);
    }

    // A tool's loupe that is supported takes the finger instead of the magnifier, with the
    // toolkit's TextLoupe's calls: begin(item, point, caretRect, tracksCaret) at the long press, with the
    // editor as the item, move(point, caretRect, tracksCaret) with every move, end() at the
    // release, the finger and the caret in the editor's coordinates. It follows the caret
    // where the long press moves the cursor (UITextLoupeSession's trackingCaret), the finger
    // for a handle's drag. One that is not supported, or declines, leaves it to the magnifier.
    function test_loupeHook() {
        const stage = createStage();
        const field = stage.field;
        const loupe = stage.loupe;
        stage.Theme.selectionLoupe = loupe;
        field.forceActiveFocus();
        let at = testCase.holdAt(field, 8);
        compare(field.selectionHandles.magnifier, null);
        compare(loupe.calls.join(" "), "begin");
        compare(loupe.lastTracksCaret, true);
        verify(loupe.lastCaret.width > 0 && loupe.lastCaret.height > 0, "never empty");
        compare(loupe.lastItem, field);
        const finger = field.mapFromItem(null, at.x, at.y);
        // the touch of a test lands on a whole pixel
        fuzzyCompare(loupe.lastPoint.x, finger.x, 0.5);
        fuzzyCompare(loupe.lastPoint.y, finger.y, 0.5);
        const caret = field.mapFromItem(null, testCase.sceneOf(field, 8));
        const lineHeight = field.selectionHandles.lineHeight;
        fuzzyCompare(loupe.lastCaret.y, caret.y - lineHeight / 2 - 1, 0.01);
        fuzzyCompare(loupe.lastCaret.height, lineHeight + 2, 0.01);
        const gamma = testCase.sceneOf(field, 13);
        testCase.moveAlong(at, Qt.point(gamma.x + 1, at.y));
        compare(field.cursorPosition, 13);
        verify(loupe.calls.length > 2);
        verify(testCase.allMoves(loupe.calls), loupe.calls.join(" "));
        compare(loupe.lastTracksCaret, true);
        testCase.lift(gamma.x + 1, at.y);
        compare(loupe.calls[loupe.calls.length - 1], "end");
        compare(field.selectionHandles.magnifier, null);

        // a handle's drag: it tracks the caret too
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.selectBeta(field);
        loupe.calls = [];
        const box = testCase.sceneRect(field.endHandleItem);
        const from = Qt.point(box.x + box.width / 2, box.y + box.height / 2);
        testCase.press(from.x, from.y);
        testCase.moveAlong(from, Qt.point(from.x + 30, from.y));
        compare(loupe.calls[0], "begin");
        compare(loupe.lastTracksCaret, true);
        testCase.lift(from.x + 30, from.y);
        compare(loupe.calls[loupe.calls.length - 1], "end");

        // declined: the magnifier
        loupe.accepts = false;
        loupe.calls = [];
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        at = testCase.holdAt(field, 8);
        verify(testCase.magnifierOf(field));
        testCase.lift(at.x, at.y);
        compare(loupe.calls.join(" "), "begin");

        loupe.supported = false;
        loupe.calls = [];
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        at = testCase.holdAt(field, 8);
        verify(testCase.magnifierOf(field));
        testCase.lift(at.x, at.y);
        compare(loupe.calls.length, 0);
    }

    // The phases of a long press in a text of several lines with the focus, as on iOS (native,
    // measured on iOS against UITextView; decision 0024): the loupe while the finger stays on
    // its line or goes up, the cursor on the finger's line at its x and the loupe's caret at the
    // finger past a line's end; the first move down ends the loupe, and the floating cursor
    // shows from the line above the finger's, going floatingRatio as far as the finger, at its
    // x, in the cursor's color, with the cursor grey (176) and one line high under it; at the
    // release it slides to the cursor in 150 ms
    function test_longPressPhases() {
        const stage = createStage();
        const field = stage.lines;
        const edit = field.editor;
        const handles = field.selectionHandles;
        const loupe = stage.loupe;
        const lineHeight = handles.lineHeight;
        stage.Theme.selectionLoupe = loupe;
        field.forceActiveFocus();
        // a press on "Three words", the third line
        const three = edit.text.indexOf("Three");
        const box = edit.positionToRectangle(three + 2);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        compare(loupe.calls.join(" "), "begin");
        // up a line: the loupe goes with it, the cursor on the finger's line
        const up = Qt.point(at.x, testCase.lineMiddleInScene(field, 1));
        testCase.moveAlong(at, up);
        compare(handles.floatingCursorItem, null);
        compare(loupe.calls[loupe.calls.length - 1], "move");
        compare(handles.lineIndex(edit.cursorPosition), 1);
        fuzzyCompare(loupe.lastCaret.y + 1, handles.viewport.mapToItem(edit, 0, handles.lineCorner(edit.cursorPosition).y).y, 0.01);
        // 20 down, over the next line: less than the 30 of floatingDownSlop, so the loupe stays,
        // and the cursor on its line (native, measured on iOS against UITextView)
        testCase.moveTo(up.x, up.y + 20);
        compare(handles.floatingCursorItem, null);
        compare(loupe.calls[loupe.calls.length - 1], "move");
        compare(handles.lineIndex(edit.cursorPosition), 1);
        // a trembling finger, 3 down and up: nothing
        testCase.moveTo(up.x, up.y + 3);
        testCase.moveTo(up.x, up.y);
        compare(handles.floatingCursorItem, null);
        compare(handles.lineIndex(edit.cursorPosition), 1);
        // past the end of "Two", on its line: the cursor at the end, drawn grey, the floating
        // cursor at the finger's x on the line, and the loupe goes on with its caret there
        // (native, measured on iOS against UITextView)
        const right = field.mapToItem(null, field.width - 40, 0).x;
        testCase.moveTo(right, up.y);
        compare(edit.cursorPosition, edit.text.indexOf("\nThree"));
        const fingerInEdit = edit.mapFromItem(null, right, up.y).x;
        fuzzyCompare(loupe.lastCaret.x, fingerInEdit + handles.caretShift(fingerInEdit), 0.5);
        compare(loupe.calls[loupe.calls.length - 1], "move");
        const beyond = handles.floatingCursorItem as Rectangle;
        verify(beyond, "the floating cursor past the line's end");
        fuzzyCompare(beyond.mapToItem(null, 0, 0).x + 0.5, right, 0.6);
        fuzzyCompare(beyond.mapToItem(null, 0, 0).y + 1, testCase.lineTopInScene(field, 1), 0.01);
        verify(Qt.colorEqual(testCase.caretOf(edit).color, Qt.rgba(176 / 255, 176 / 255, 176 / 255, 1)));
        // back over the text: gone
        testCase.moveTo(up.x, up.y);
        compare(handles.floatingCursorItem, null);
        testCase.moveTo(right, up.y);
        // down past the slop: the loupe goes, the floating cursor shows on the line above the
        // finger's
        const down = up.y + handles.floatingDownSlop + 2;
        testCase.moveTo(right, down);
        compare(loupe.calls[loupe.calls.length - 1], "end");
        const floating = handles.floatingCursorItem as Rectangle;
        verify(floating);
        const fingerLine = Math.floor((edit.mapFromItem(null, right, down).y - edit.topPadding) / lineHeight);
        const top0 = edit.mapToItem(null, 0, edit.topPadding + (fingerLine - 1) * lineHeight).y;
        // grown by 1 above (editable.dart:28-33)
        fuzzyCompare(floating.mapToItem(null, 0, 0).y + 1, top0, 0.01);
        // down 20, staying in the field: the floating cursor 0.55 of it, at the finger's x
        testCase.moveAlong(Qt.point(right, down), Qt.point(right - 20, down + 20));
        fuzzyCompare(floating.mapToItem(null, 0, 0).y + 1, top0 + handles.floatingRatio * 20, 0.6);
        // its caret's corner at the finger, grown by 0.5 to the sides (editable.dart:28-33)
        fuzzyCompare(floating.mapToItem(null, 0, 0).x + 0.5, right - 20, 0.6);
        compare(loupe.calls.filter(call => call === "begin").length, 1);
        compare(handles.magnifier, null);
        // in the cursor's color, as opaque (native)
        verify(Qt.colorEqual(floating.color, field.cursorColor), floating.color);
        // the cursor under it: the place there, grey (176) and one line high
        const under = handles.viewport.mapToItem(edit, floating.mapToItem(handles.viewport, floating.width / 2, 0).x, floating.mapToItem(handles.viewport, 0, 1).y + lineHeight / 2);
        compare(edit.cursorPosition, edit.positionAt(under.x, under.y));
        const caret = testCase.caretOf(edit);
        verify(Qt.colorEqual(caret.color, Qt.rgba(176 / 255, 176 / 255, 176 / 255, 1)), caret.color);
        fuzzyCompare(caret.height, lineHeight, 0.001);
        // the release: it slides to the cursor, then is gone; the cursor stays
        const ghost = edit.cursorPosition;
        testCase.lift(right - 20, down + 20);
        verify(handles.floatingCursorItem, "it slides");
        tryCompare(handles, "floatingCursorItem", null, 1000);
        compare(edit.cursorPosition, ghost);
    }

    // A second finger during a long press moves nothing and ends nothing; its tap shows the
    // toolbar for the cursor there, and the long press goes on with its finger (native,
    // measured on iOS against UITextView)
    function test_secondFinger() {
        const stage = createStage();
        const field = stage.lines;
        const edit = field.editor;
        const handles = field.selectionHandles;
        const loupe = stage.loupe;
        stage.Theme.selectionLoupe = loupe;
        field.forceActiveFocus();
        const box = edit.positionToRectangle(2);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        compare(loupe.calls.join(" "), "begin");
        const root = testCase.Window.window.contentItem;
        const touch = touchEvent(root);
        touch.stationary(0).press(1, root, at.x + 80, at.y + 100).commit();
        wait(0);
        touch.stationary(0).release(1, root, at.x + 80, at.y + 100).commit();
        wait(0);
        verify(loupe.calls.indexOf("end") < 0, loupe.calls.join(" "));
        verify(handles.holding);
        compare(edit.cursorPosition, 2);
        verify(handles.toolbar as CupertinoTextSelectionToolbar, "the toolbar after the tap");
        // the first finger goes on
        const gamma = edit.mapToItem(null, edit.positionToRectangle(12).x + 1, 0).x;
        touch.move(0, root, gamma, at.y).commit();
        wait(0);
        compare(edit.cursorPosition, 12);
        touch.release(0, root, gamma, at.y).commit();
        wait(0);
        compare(loupe.calls[loupe.calls.length - 1], "end");
    }

    // What the cursor delegate of an editor draws
    function caretOf(editor: Item): Rectangle {
        for (let i = 0; i < editor.children.length; ++i) {
            const child = editor.children[i];
            if (child instanceof TextFieldCursor)
                return (child as TextFieldCursor).caretItem as Rectangle;
        }
        return null;
    }

    // A long press past the end of a line, let go there: the floating cursor slides back to
    // the line's end, where the cursor stays (native, measured on iOS against UITextView)
    function test_pastLineEndRelease() {
        const stage = createStage();
        const field = stage.lines;
        const edit = field.editor;
        const handles = field.selectionHandles;
        field.forceActiveFocus();
        const two = edit.text.indexOf("Two");
        const box = edit.positionToRectangle(two + 1);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        const right = field.mapToItem(null, field.width - 40, 0).x;
        testCase.moveAlong(at, Qt.point(right, at.y));
        verify(handles.floatingCursorItem);
        testCase.lift(right, at.y);
        verify(handles.floatingCursorItem, "it slides back");
        tryCompare(handles, "floatingCursorItem", null, 1000);
        compare(edit.cursorPosition, two + 3);
    }

    // The top of a line of a text of several lines, in the scene
    function lineTopInScene(field: MultilineTextField, line: int): real {
        return field.editor.mapToItem(null, 0, field.editor.topPadding + line * field.selectionHandles.lineHeight).y;
    }

    // The middle of a line of a text of several lines, in the scene
    function lineMiddleInScene(field: MultilineTextField, line: int): real {
        const handles = field.selectionHandles;
        return field.editor.mapToItem(null, 0, field.editor.topPadding + (line + 0.5) * handles.lineHeight).y;
    }

    function allMoves(calls: var): bool {
        for (let i = 1; i < calls.length; ++i) {
            if (calls[i] !== "move")
                return false;
        }
        return true;
    }

    // cupertino_ui's toolbar with the Cupertino labels, its arrow's tip 8 above the selection,
    // the buttons as high as the highest less 7 above and below; a button does what the
    // framework's does (text_selection_toolbar.dart:17-40, :74-111;
    // text_selection_toolbar_button.dart:11-26; localizations.dart:524-548)
    function test_toolbar() {
        const stage = createStage();
        const field = stage.field;
        stage.other.forceActiveFocus();
        const at = testCase.holdAt(stage.readOnly, 2);
        testCase.lift(at.x, at.y);
        compare(stage.readOnly.selectedText, "alpha");
        const toolbar = stage.readOnly.selectionHandles.toolbar as CupertinoTextSelectionToolbar;
        verify(toolbar);
        compare(stage.readOnly.selectionHandles.labels.join(", "), "Copy");
        verify(toolbar.above);
        const body = testCase.sceneRect(toolbar.containerItem);
        const button = toolbar.buttonAt(0);
        verify(button);
        compare(button.text, "Copy");
        fuzzyCompare(body.height, button.height - 14, 0.001);
        verify(button.height >= 44);
        // the arrow's tip 8 above the selection's top
        const top = stage.readOnly.selectionHandles.viewport.mapToItem(null, 0, stage.readOnly.selectionHandles.selectionBox().y).y;
        fuzzyCompare(body.y + body.height + 7, top - 8, 0.01);
        compare(stage.readOnly.selectionHandles.labelOf("selectAll", true), "Select All");
        compare(stage.readOnly.selectionHandles.labelOf("share", true), "Share...");
        // tapped, it copies and goes
        const center = button.mapToItem(null, button.width / 2, button.height / 2);
        testCase.press(center.x, center.y);
        testCase.lift(center.x, center.y);
        compare(stage.readOnly.selectionHandles.toolbar, null);
        verify(field);
    }

    // The buttons that do not fit go to further pages, behind a chevron, and a chevron turns
    // the page (text_selection_toolbar.dart:807-899)
    function test_toolbarPages() {
        const toolbar = createTemporaryObject(pagesComponent, testCase.parent) as CupertinoTextSelectionToolbar;
        verify(toolbar);
        wait(0);
        verify(toolbar.nextItem, "a next chevron");
        compare(toolbar.backItem, null);
        verify(toolbar.buttonAt(0));
        compare(toolbar.buttonAt(toolbar.labels.length - 1), null);
        verify(toolbar.width <= 200 - 16 + 0.01, toolbar.width);
        const next = toolbar.nextItem;
        mouseClick(next, next.width / 2, next.height / 2);
        tryCompare(toolbar, "page", 1, 1000);
        verify(toolbar.backItem, "a back chevron");
        compare(toolbar.buttonAt(0), null);
    }

    // A tool's menu that is supported shows instead of the toolbar, with the actions and the
    // selection's box; its choice is the button's, a Paste with a text pastes that text, and a
    // menu the system closes hides the toolbar and leaves the handles
    function test_menuHook() {
        const stage = createStage();
        const field = stage.field;
        stage.Theme.selectionMenu = stage.menu;
        testCase.selectBeta(field);
        const handles = field.selectionHandles;
        compare(handles.toolbar, null);
        compare(stage.menu.calls.join(" "), "show");
        compare(stage.menu.lastItem, field);
        // the system's menu has Look Up after the toolbar's actions, for a selection that is
        // not empty (flutter: widgets/editable_text.dart:2140-2197, :2700-2708); the toolbar
        // has not
        compare(stage.menu.lastActions.join(","), handles.actions.concat(["lookUp"]).join(","));
        compare(handles.actions.indexOf("lookUp"), -1);
        compare(stage.menu.lastText, "beta");
        // the selection's box with the handles' knobs (test_menuRectHoldsTheKnobs())
        const box = handles.withKnobs(handles.selectionBox());
        const corner = handles.viewport.mapToItem(field, box.x, box.y);
        fuzzyCompare(stage.menu.lastRect.x, corner.x, 0.01);
        fuzzyCompare(stage.menu.lastRect.y, corner.y, 0.01);
        fuzzyCompare(stage.menu.lastRect.width, box.width, 0.01);
        stage.menu.triggered("paste", "omega");
        compare(field.text, "alpha omega gamma delta");
        compare(handles.toolbarShowing, false);
        // shown again, closed by the system: the handles stay
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        let word = testCase.middleOf(field, 8);
        testCase.doubleTap(field, word.x, word.y);
        compare(field.selectedText, "omega");
        verify(handles.toolbarShowing);
        stage.menu.closed();
        compare(handles.toolbarShowing, false);
        verify(field.endHandleItem);
        // the toolbar goes and takes the menu with it
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        word = testCase.middleOf(field, 14);
        testCase.doubleTap(field, word.x, word.y);
        compare(field.selectedText, "gamma");
        verify(handles.toolbarShowing);
        stage.menu.calls = [];
        stage.other.forceActiveFocus();
        compare(stage.menu.calls[stage.menu.calls.length - 1], "hide");
    }

    // The order of a gesture on a field without the focus: the field has the focus before
    // its selection changes and before the system's menu shows. UIKit shows a menu of its
    // own for Qt's text when the field becomes the first responder with a selection already
    // set (the toolkit's docs/text.md); the source gives the focus first too (flutter:
    // widgets/text_selection.dart:2748-2793, :2953-2960)
    property var events: []
    property TextField watched: null

    function recordFocus() {
        if (testCase.watched?.activeFocus)
            testCase.events.push("focus");
    }

    function recordSelection() {
        if (testCase.watched && testCase.watched.selectionStart !== testCase.watched.selectionEnd)
            testCase.events.push("selection");
    }

    function focusBefore(gesture: string) {
        const stage = createStage();
        const field = stage.field;
        stage.Theme.selectionMenu = stage.menu;
        stage.menu.log = testCase.events;
        stage.other.forceActiveFocus();
        testCase.events.length = 0;
        testCase.watched = field;
        field.activeFocusChanged.connect(testCase.recordFocus);
        field.selectionStartChanged.connect(testCase.recordSelection);
        field.selectionEndChanged.connect(testCase.recordSelection);
        testCase.selectBeta(field);
        field.activeFocusChanged.disconnect(testCase.recordFocus);
        field.selectionStartChanged.disconnect(testCase.recordSelection);
        field.selectionEndChanged.disconnect(testCase.recordSelection);
        testCase.watched = null;
        stage.menu.log = null;
        const focus = testCase.events.indexOf("focus");
        const selection = testCase.events.indexOf("selection");
        const show = testCase.events.indexOf("show");
        verify(focus >= 0 && selection >= 0 && show >= 0, testCase.events.join(" "));
        verify(focus < selection, testCase.events.join(" "));
        verify(selection < show, testCase.events.join(" "));
    }

    function test_focusBeforeSelection_data(): list<var> {
        return [
            // a long press in this field selects no word (test_longPressInAnUnfocusedField())
            {
                "tag": "double tap"
            }
        ];
    }

    function test_focusBeforeSelection(row: var) {
        testCase.focusBefore(row.tag);
    }

    // The menu of the cursor, shown by a tap on the cursor of a field with the focus
    function showCaretMenu(field: TextField) {
        field.forceActiveFocus();
        const end = testCase.middleOf(field, 10);
        testCase.tap(field, end.x, end.y);
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        compare(field.cursorPosition, 10);
        testCase.tap(field, end.x, end.y);
        wait(0);
    }

    // The system's menu of the cursor has UIKit's Select after Paste and before Select All
    // (native, measured on iOS against UITextView and UITextField; the source's has none): it
    // selects the word that ends or starts at the cursor, and the menu shows again with the selection's actions.
    // A field that hides its text and an empty one have none.
    function test_menuSelect() {
        const stage = createStage();
        const field = stage.field;
        stage.Theme.selectionMenu = stage.menu;
        // text on the clipboard where it is the process's own, so that Paste is there
        const ownClipboard = Qt.platform.pluginName === "offscreen";
        if (ownClipboard) {
            stage.source.selectAll();
            stage.source.copy();
        }
        testCase.showCaretMenu(field);
        const handles = field.selectionHandles;
        compare(stage.menu.calls.join(" "), "show");
        let actions = stage.menu.lastActions;
        const select = actions.indexOf("select");
        verify(select >= 0, actions.join(","));
        compare(actions[select + 1], "selectAll", actions.join(","));
        if (ownClipboard)
            compare(actions[select - 1], "paste", actions.join(","));
        compare(handles.actions.indexOf("select"), -1);
        stage.menu.triggered("select", "");
        wait(0);
        compare(field.selectedText, "beta");
        compare(stage.menu.calls.join(" "), "show show");
        actions = stage.menu.lastActions;
        verify(actions.indexOf("copy") >= 0, actions.join(","));
        compare(actions.indexOf("select"), -1, actions.join(","));
        verify(field.endHandleItem);
        // hidden, and empty: no Select. The list the system's menu gets for the cursor, read
        // directly, so that neither the clipboard nor a menu of before can decide it
        field.echoMode = TextInput.Password;
        field.cursorPosition = 10;
        verify(handles.collapsed);
        verify(handles.menuActions.indexOf("selectAll") >= 0, handles.menuActions.join(","));
        compare(handles.menuActions.indexOf("select"), -1, handles.menuActions.join(","));
        field.echoMode = TextInput.Normal;
        field.text = "";
        verify(handles.collapsed);
        compare(handles.menuActions.indexOf("select"), -1, handles.menuActions.join(","));
    }

    // Select at a word's edge takes the word that ends at the cursor, else the one that
    // starts there, else the one before the spaces before it, as UIKit's (native, measured on
    // iOS against UITextField)
    function test_menuSelectAtTheEdge_data(): list<var> {
        return [
            {
                "tag": "the end of the text",
                "text": "Hello Qt",
                "position": 8,
                "selected": "Qt"
            },
            {
                "tag": "the end of a word before signs",
                "text": "https://example",
                "position": 5,
                "selected": "https"
            },
            {
                "tag": "the start of a word after a space",
                "text": "hello world",
                "position": 6,
                "selected": "world"
            },
            {
                "tag": "the end of a word before a space",
                "text": "hello world",
                "position": 5,
                "selected": "hello"
            },
            {
                "tag": "after a space at the end",
                "text": "music ",
                "position": 6,
                "selected": "music"
            }
        ];
    }

    function test_menuSelectAtTheEdge(row: var) {
        const stage = createStage();
        const field = stage.field;
        field.text = row.text;
        field.forceActiveFocus();
        field.cursorPosition = row.position;
        const handles = field.selectionHandles;
        compare(handles.menuActions.indexOf("select") >= 0, true, handles.menuActions.join(","));
        handles.trigger("select");
        compare(field.selectedText, row.selected);
    }

    // Not supported, or a text that cannot be edited: the toolbar
    function test_menuFallback() {
        const stage = createStage();
        stage.Theme.selectionMenu = stage.menu;
        stage.menu.supported = false;
        testCase.selectBeta(stage.field);
        verify(testCase.toolbarOf(stage.field));
        compare(stage.menu.calls.length, 0);
        stage.menu.supported = true;
        stage.other.forceActiveFocus();
        const at = testCase.holdAt(stage.readOnly, 2);
        testCase.lift(at.x, at.y);
        verify(stage.readOnly.selectionHandles.toolbar as CupertinoTextSelectionToolbar);
        compare(stage.menu.calls.length, 0);
    }

    // A magnifier that is still going when its field goes goes with it, before its going has
    // ended (it says gone only then), and reads nothing of the field that is gone
    function test_magnifierGoesWithTheField() {
        const stage = createStage();
        const field = stage.field;
        stage.other.forceActiveFocus();
        const at = testCase.holdAt(field, 8);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        tryCompare(magnifier, "progress", 1, 1000);
        let ended = 0;
        magnifier.gone.connect(() => ++ended);
        const top = magnifier.parent;
        testCase.lift(at.x, at.y);
        failOnWarning(/.?/);
        stage.destroy();
        const left = () => {
            for (let i = 0; i < top.children.length; ++i) {
                if (top.children[i] instanceof CupertinoTextMagnifier)
                    return true;
            }
            return false;
        };
        tryVerify(() => !left(), 2000, "a magnifier is left");
        compare(ended, 0, "the magnifier went only at the end of its going");
    }

    // The system's menu and loupe that were shown are the ones hidden, also where what would
    // be shown now has changed meanwhile: here the platform
    function test_menuAndLoupeThatWereShownGo() {
        const stage = createStage();
        const field = stage.field;
        stage.Theme.selectionMenu = stage.menu;
        testCase.selectBeta(field);
        compare(stage.menu.calls.join(" "), "show");
        stage.Theme.platform = Theme.Android;
        compare(stage.menu.calls.join(" "), "show hide");
        // a choice of the menu that went does nothing more
        stage.menu.triggered("cut", "");
        compare(field.text, testCase.words);

        stage.Theme.platform = Theme.IOS;
        stage.Theme.selectionLoupe = stage.loupe;
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        const at = testCase.holdAt(field, 8);
        compare(stage.loupe.calls.join(" "), "begin");
        stage.Theme.platform = Theme.Android;
        testCase.lift(at.x, at.y);
        compare(stage.loupe.calls[stage.loupe.calls.length - 1], "end");
    }

    // A handle that goes while its drag holds, with the focus here, ends the drag: no handle of
    // it comes back with the focus, and a tap is a tap again. On iOS the press on the drawn
    // handle begins the drag before the finger moves.
    function test_handleGoesWhileDragged() {
        const stage = createStage();
        const field = stage.field;
        testCase.selectBeta(field);
        const box = testCase.sceneRect(field.endHandleItem);
        const from = Qt.point(box.x + box.width / 2, box.y + box.height / 2);
        testCase.press(from.x, from.y);
        stage.other.forceActiveFocus();
        compare(field.endHandleItem, null);
        // the handle is gone when the finger is lifted
        wait(50);
        testCase.lift(from.x, from.y);
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        field.forceActiveFocus();
        compare(field.endHandleItem, null);
        compare(field.startHandleItem, null);
        // on iOS a tap puts the cursor at the nearer edge of the word: gamma's end
        const word = testCase.middleOf(field, 15);
        testCase.tap(field, word.x, word.y);
        compare(field.cursorPosition, 16);
    }

    // With the platform's controls nothing of the style's menu, loupe and their actions is
    // there or worked out
    function test_platformControlsAskNothing() {
        const stage = createStage();
        stage.Theme.selectionControls = Theme.PlatformControls;
        stage.Theme.selectionMenu = stage.menu;
        stage.Theme.selectionLoupe = stage.loupe;
        const field = stage.field;
        field.forceActiveFocus();
        field.select(6, 10);
        const handles = field.selectionHandles;
        compare(handles.systemMenu(), null);
        compare(handles.loupe(), null);
        compare(handles.menuActions.length, 0);
        stage.Theme.platform = Theme.MacOS;
        compare(handles.systemMenu(), null);
        compare(stage.menu.calls.length, 0);
        compare(stage.loupe.calls.length, 0);
    }

    // The rectangle the system's menu gets has the knobs of the handles in it, as UITextView's
    // target rectangle has, so that the system puts the menu where the knobs take the finger
    function test_menuRectHoldsTheKnobs() {
        const stage = createStage();
        const field = stage.field;
        stage.Theme.selectionMenu = stage.menu;
        testCase.selectBeta(field);
        compare(stage.menu.calls.join(" "), "show");
        const start = field.startHandleItem;
        const end = field.endHandleItem;
        verify(start && end);
        const top = start.mapToItem(field, 0, 0).y;
        const bottom = end.mapToItem(field, 0, end.height).y;
        const rect = stage.menu.lastRect;
        verify(rect.y <= top + 0.01, rect.y + " above " + top);
        verify(rect.y + rect.height >= bottom - 0.01, (rect.y + rect.height) + " below " + bottom);
    }

    // The loupe of a long press comes with the long press, at 0.5 s and within a frame of it,
    // and is begun at once: nothing of ours fades it in or comes before it; also where another
    // field had the focus, which this one takes first
    function test_loupeAtTheLongPress_data(): list<var> {
        return [
            {
                "tag": "with the focus",
                "focused": true
            },
            {
                "tag": "another field with the focus",
                "focused": false
            }
        ];
    }

    function test_loupeAtTheLongPress(row: var) {
        const stage = createStage();
        const field = stage.field;
        const loupe = stage.loupe;
        stage.Theme.selectionLoupe = loupe;
        if (row.focused)
            field.forceActiveFocus();
        else
            stage.other.forceActiveFocus();
        const place = testCase.sceneOf(field, 8);
        const pressed = Date.now();
        testCase.press(place.x + 1, place.y);
        tryVerify(() => loupe.calls.length > 0, 1000);
        const began = loupe.beganAt - pressed;
        // 0.5 s; the timers of a test run here may be some 5 % early and a few frames late,
        // and the 0.15 s of a press held elsewhere are far beyond
        verify(began >= 470 && began <= 560, "begun after " + began + " ms");
        compare(loupe.calls.join(" "), "begin");
        verify(field.activeFocus);
        // and none of ours fades in meanwhile
        compare(field.selectionHandles.magnifier, null);
        testCase.lift(place.x + 1, place.y);
    }

    // The release of a long press that went the cursor's way shows no menu on iOS in a field of
    // one line, whether it rested or moved, also in a field that had no focus, as UITextField's
    // (native; a text of several lines with the focus shows it, test_iosFocusedLongPressMenu()
    // in tst_selectionlook.qml); one that
    // selected words (a field that can only be read) shows it, as the source's
    function test_caretWayLongPressShowsNoMenu() {
        const stage = createStage();
        const field = stage.field;
        stage.Theme.selectionMenu = stage.menu;
        field.forceActiveFocus();
        let at = testCase.holdAt(field, 8);
        testCase.lift(at.x, at.y);
        wait(0);
        compare(field.selectionHandles.toolbarShowing, false);
        compare(stage.menu.calls.length, 0);
        const gamma = testCase.sceneOf(field, 14);
        for (const focused of [true, false]) {
            wait(Application.styleHints.mouseDoubleClickInterval + 50);
            if (!focused)
                stage.other.forceActiveFocus();
            at = testCase.holdAt(field, 8);
            testCase.moveAlong(at, Qt.point(gamma.x + 1, at.y));
            testCase.lift(gamma.x + 1, at.y);
            wait(0);
            compare(field.selectionHandles.toolbarShowing, false, focused ? "with the focus" : "without it");
            compare(stage.menu.calls.length, 0);
        }
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        at = testCase.holdAt(stage.readOnly, 8);
        const end = testCase.sceneOf(stage.readOnly, 14);
        testCase.moveAlong(at, Qt.point(end.x + 1, at.y));
        testCase.lift(end.x + 1, at.y);
        wait(0);
        compare(stage.readOnly.selectedText, "beta gamma");
        compare(stage.readOnly.selectionHandles.toolbarShowing, true);
    }

    // A long press in an editable field of one line goes the cursor's way also without the
    // focus, as UITextField's (native): it takes the focus and selects no word
    function test_longPressInAnUnfocusedField() {
        const stage = createStage();
        const field = stage.field;
        stage.other.forceActiveFocus();
        const at = testCase.holdAt(field, 8);
        verify(field.activeFocus);
        compare(field.selectedText, "");
        compare(field.cursorPosition, 8);
        testCase.lift(at.x, at.y);
        wait(0);
        compare(field.selectedText, "");
        compare(field.cursorPosition, 8);
    }

    // The toolkit's TextLoupe, as its header has it (supported, active, begin(), move(), end())
    component Loupe: QtObject {
        property bool supported: true
        property bool active: false
        // what begin() answers
        property bool accepts: true
        property var calls: []
        property Item lastItem
        property point lastPoint
        property rect lastCaret
        property bool lastTracksCaret: false
        // when begin() was called, in ms since the epoch
        property real beganAt: 0

        function begin(item: Item, point: point, caret: rect, tracksCaret: bool): bool {
            calls.push("begin");
            beganAt = Date.now();
            lastItem = item;
            lastPoint = point;
            lastCaret = caret;
            lastTracksCaret = tracksCaret;
            active = accepts;
            return accepts;
        }

        function move(point: point, caret: rect, tracksCaret: bool) {
            calls.push("move");
            lastPoint = point;
            lastCaret = caret;
            lastTracksCaret = tracksCaret;
        }

        function end() {
            calls.push("end");
            active = false;
        }
    }

    component Menu: QtObject {
        property bool supported: true
        property var calls: []
        // a list the test reads the order of the calls in, with other events
        property var log: null
        property Item lastItem
        property rect lastRect
        property var lastActions: []
        property string lastText

        signal triggered(string action, string text)
        signal closed

        function show(item: Item, rect: rect, actions: list<string>, text: string): bool {
            calls.push("show");
            log?.push("show");
            lastItem = item;
            lastRect = rect;
            lastActions = actions;
            lastText = text;
            return true;
        }

        function hide() {
            calls.push("hide");
        }
    }

    component Stage: Item {
        property alias field: field
        property alias other: other
        property alias readOnly: readOnly
        property alias lines: lines
        property alias loupe: loupe
        property alias menu: menu
        property alias source: source

        anchors.fill: parent

        Loupe {
            id: loupe
        }

        Menu {
            id: menu
        }

        TextField {
            id: field

            x: 40
            y: 150
            width: 300
            text: testCase.words
        }

        TextField {
            id: other

            x: 40
            y: 220
            width: 300
        }

        MultilineTextField {
            id: lines

            x: 40
            y: 20
            width: 300
            text: "alpha beta gamma\nTwo\nThree words\nFour five six"
        }

        TextField {
            id: readOnly

            x: 40
            y: 290
            width: 300
            readOnly: true
            text: testCase.words
        }

        TextInput {
            id: source

            visible: false
            text: "Clipboard text"
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: pagesComponent

        CupertinoTextSelectionToolbar {
            Theme.platform: Theme.IOS
            bounds: Qt.rect(0, 0, 200, 400)
            anchorAbove: Qt.point(100, 200)
            anchorBelow: Qt.point(100, 220)
            labels: ["Cut", "Copy", "Paste", "Select All", "Share..."]
        }
    }
}
