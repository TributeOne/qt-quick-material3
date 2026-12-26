// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// What a drag of the selection and a long press bring into view with Theme.StyleControls
// (TextSelectionHandles.qml, revealCursor()): the source's EditableText.bringIntoView with
// RenderObject.showOnScreen after every change of the selection by a drag, and on iOS and
// macOS by a long press (flutter: widgets/editable_text.dart:4755-4761, :4781-4803,
// :5171-5177): the end that is to show, in the field and in the Flickables around it.
TestCase {
    id: testCase

    property bool activationLost: false

    name: "SelectionAutoScroll"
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

    function createStage(platform: int): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.selectionControls = Theme.StyleControls;
        return stage;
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
        // the look of CaretReveal comes with the frame
        wait(20);
    }

    function moveAlong(from: point, to: point, steps: int) {
        for (let i = 1; i <= steps; ++i)
            testCase.moveTo(from.x + (to.x - from.x) * i / steps, from.y + (to.y - from.y) * i / steps);
    }

    function lift(x: real, y: real) {
        const root = testCase.Window.window.contentItem;
        touchEvent(root).release(0, root, x, y).commit();
        testCase.skipIfActivationLost();
        wait(0);
    }

    function handleCenter(handle: Item): point {
        return handle.mapToItem(null, handle.width / 2, handle.height / 2);
    }

    // On Android a drag of the start handle brings the start into view, the base that
    // changes (editable_text.dart:4796-4801): past the field's left edge the text scrolls
    // back to the start
    function test_startHandleRevealsTheStart() {
        const stage = createStage(Theme.Android);
        const field = stage.narrow;
        field.forceActiveFocus();
        field.cursorPosition = field.length;
        wait(0);
        const input = field.inputItem;
        // the last word, in view at the end
        const word = field.positionToRectangle(field.length - 2);
        testCase.doubleTap(input, word.x + 1, input.height / 2);
        compare(field.selectedText, "theta");
        const from = testCase.handleCenter(field.startHandleItem);
        const left = input.mapToItem(null, 0, 0).x;
        // to beyond the field's left edge, in steps of 10
        testCase.press(from.x, from.y);
        testCase.moveAlong(from, Qt.point(left - 20, from.y), Math.ceil((from.x - left + 20) / 10));
        testCase.lift(left - 20, from.y);
        verify(field.selectionStart < field.length - 5, "the start went back to " + field.selectionStart);
        const start = field.positionToRectangle(field.selectionStart).x;
        verify(start >= -0.5 && start <= input.width + 0.5, "the start shows: " + start);
    }

    // The Flickable around the field shows the line that the drag of a handle has reached, at
    // once and without scrollPadding (RenderObject.showOnScreen, editable_text.dart:5171-5177)
    function test_pageFollowsTheHandle() {
        const stage = createStage(Theme.Android);
        const field = stage.lines;
        const edit = field.editor;
        field.forceActiveFocus();
        const page = stage.page;
        compare(page.contentY, 0);
        // the first word, by a long press, then its end handle down past the page's bottom
        const box = edit.positionToRectangle(1);
        const at = edit.mapToItem(null, box.x, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        testCase.lift(at.x, at.y);
        compare(edit.selectedText, "one");
        const from = testCase.handleCenter(field.endHandleItem);
        const bottom = page.mapToItem(null, 0, page.height).y;
        testCase.press(from.x, from.y);
        testCase.moveAlong(from, Qt.point(from.x, bottom + 60), 40);
        // whatever else may scroll it has come to rest
        wait(200);
        verify(page.contentY > 0, "the page scrolled: " + page.contentY);
        // the line of the selection's end shows with its bottom at the page's bottom: no
        // scrollPadding
        // the style's line (TextSelectionHandles.lineCorner(), its lineHeight)
        const handles = field.selectionHandles;
        const corner = handles.lineCorner(edit.selectionEnd);
        const line = handles.viewport.mapToItem(page, corner.x, corner.y + handles.lineHeight);
        fuzzyCompare(line.y, page.height, 1);
        testCase.lift(from.x, bottom + 60);
    }

    // The scrolling of iOS (native, measured on iOS against UITextView; decision 0024): a
    // field of one line scrolls while the finger that drags a handle is held more than 12
    // beyond its edge, steady at 150 a second, and not at all 8 beyond it; what the finger
    // selects stays in what shows
    function test_iosLineScrollsWhileHeld() {
        const stage = createStage(Theme.IOS);
        const field = stage.narrow;
        const input = field.inputItem;
        const handles = field.selectionHandles;
        field.forceActiveFocus();
        field.cursorPosition = 0;
        wait(0);
        const word = field.positionToRectangle(2);
        testCase.doubleTap(input, word.x + 1, input.height / 2);
        compare(field.selectedText, "alpha");
        const from = testCase.handleCenter(field.endHandleItem);
        const right = input.mapToItem(null, input.width, 0).x;
        testCase.press(from.x, from.y);
        // 8 beyond the edge: no scrolling, the end at what shows last
        testCase.moveAlong(from, Qt.point(right + 8, from.y), 20);
        const lastShown = field.positionAt(input.x + input.width, input.y + input.height / 2);
        wait(300);
        compare(field.selectionEnd, lastShown);
        // 20 beyond it, held: on at 150 a second
        testCase.moveTo(right + 20, from.y);
        const before = field.selectionEnd;
        wait(500);
        // the width of the letters it went on by, in the field's font
        metrics.font = field.font;
        metrics.text = field.text.substring(before, field.selectionEnd);
        const advanced = metrics.advanceWidth;
        verify(advanced > 150 * 0.5 * 0.5 && advanced < 150 * 0.5 * 1.6, "scrolled " + advanced);
        verify(field.selectionEnd > before);
        testCase.lift(right + 20, from.y);
        verify(!handles.autoScrolling);
    }

    // A text of several lines scrolls while the finger is held more than 5 below what shows,
    // after 0.1 s and faster the longer (60, 400, then 830 a second), not at its edge
    function test_iosLinesScrollWhileHeld() {
        const stage = createStage(Theme.IOS);
        const field = stage.short;
        const edit = field.editor;
        const flick = field.flickable;
        const handles = field.selectionHandles;
        // at the start, which shows
        edit.cursorPosition = 0;
        field.forceActiveFocus();
        wait(200);
        compare(flick.contentY, 0);
        const box = edit.positionToRectangle(1);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.doubleTap(field, field.mapFromItem(null, at).x, field.mapFromItem(null, at).y);
        compare(edit.selectedText, "line");
        const from = testCase.handleCenter(field.endHandleItem);
        const bottom = flick.mapToItem(null, 0, flick.height).y;
        testCase.press(from.x, from.y);
        // at the edge: nothing
        testCase.moveAlong(from, Qt.point(from.x, bottom), 10);
        wait(300);
        compare(flick.contentY, 0);
        // 20 below it, held
        testCase.moveTo(from.x, bottom + 20);
        wait(50);
        compare(flick.contentY, 0);
        tryVerify(() => flick.contentY > 0, 1000);
        const early = flick.contentY;
        wait(700);
        verify(flick.contentY > early + 100, "faster: " + early + " then " + flick.contentY);
        verify(edit.selectionEnd > edit.text.indexOf("line three"), "the end follows: " + edit.selectionEnd);
        testCase.lift(from.x, bottom + 20);
        verify(!handles.autoScrolling);
    }

    // Until the viewport has not moved for a while (a tenth of a second)
    function waitForRest(flick: Flickable) {
        let last = flick.contentY;
        let since = Date.now();
        tryVerify(() => {
            if (flick.contentY !== last) {
                last = flick.contentY;
                since = Date.now();
            }
            return !flick.moving && Date.now() - since >= 100;
        }, 2000, "the viewport at rest");
    }

    // A drag released beyond the edge leaves no scrolling behind: a long press after it, held
    // still in what shows, scrolls nothing
    function test_iosScrollEndsWithTheDrag() {
        const stage = createStage(Theme.IOS);
        const field = stage.short;
        const edit = field.editor;
        const flick = field.flickable;
        edit.cursorPosition = 0;
        field.forceActiveFocus();
        wait(200);
        const box = edit.positionToRectangle(1);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.doubleTap(field, field.mapFromItem(null, at).x, field.mapFromItem(null, at).y);
        compare(edit.selectedText, "line");
        const from = testCase.handleCenter(field.endHandleItem);
        const bottom = flick.mapToItem(null, 0, flick.height).y;
        testCase.press(from.x, from.y);
        testCase.moveAlong(from, Qt.point(from.x, bottom + 20), 10);
        tryVerify(() => flick.contentY > 0, 1000);
        testCase.lift(from.x, bottom + 20);
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        // what the release itself moves (the cursor brought into view) comes to rest first
        testCase.waitForRest(flick);
        // The long press puts the cursor on the line under it, and the caret is brought into
        // view with 1 beyond its line on iOS (MultilineTextField.qml). The drag leaves the
        // text wherever its last frame put it, so the line under the press is put wholly in
        // view first, half a line in: then only a scrolling left behind by the drag can
        // move the text
        const lineHeight = field.selectionHandles.lineHeight;
        verify(lineHeight > 0);
        flick.contentY = Math.floor(flick.contentY / lineHeight) * lineHeight + lineHeight / 2;
        wait(0);
        const scrolled = flick.contentY;
        verify(scrolled < Math.max(0, flick.contentHeight - flick.height), "room to scroll on: " + scrolled);
        const middle = flick.mapToItem(null, flick.width / 2, flick.height / 2);
        testCase.press(middle.x, middle.y);
        wait(700);
        compare(flick.contentY, scrolled);
        testCase.lift(middle.x, middle.y);
    }

    // A long press held beyond the edge of a field of one line scrolls on with what it does: in
    // a field that can only be read it selects word by word, in one that can be edited it moves
    // the cursor; and the release keeps what it reached
    function test_iosLongPressScrollKeepsItsWay_data(): list<var> {
        return [
            {
                "tag": "words",
                "focused": false
            },
            {
                "tag": "cursor",
                "focused": true
            }
        ];
    }

    function test_iosLongPressScrollKeepsItsWay(row: var) {
        const stage = createStage(Theme.IOS);
        const field = stage.narrow;
        const input = field.inputItem;
        field.readOnly = !row.focused;
        if (row.focused)
            field.forceActiveFocus();
        field.cursorPosition = 0;
        wait(0);
        const word = field.positionToRectangle(2);
        const at = input.mapToItem(null, word.x + 1, input.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        compare(field.selectedText, row.focused ? "" : "alpha");
        const right = input.mapToItem(null, input.width, 0).x;
        testCase.moveAlong(at, Qt.point(right + 20, at.y), 10);
        const edge = field.selectionEnd;
        wait(500);
        const start = field.selectionStart;
        const end = field.selectionEnd;
        verify(end > edge, "it went on from " + edge + " to " + end);
        if (row.focused) {
            compare(start, end);
        } else {
            compare(start, 0);
            verify(end === field.length || field.text[end] === " ", "a word's end: " + end);
        }
        testCase.lift(right + 20, at.y);
        wait(0);
        compare(field.selectionStart, start);
        verify(field.selectionEnd >= end, "kept: " + field.selectionEnd);
        if (row.focused)
            compare(field.selectionStart, field.selectionEnd);
    }

    // A long press held beyond a field of one line scrolls from about 15 outside the field's
    // box, and not at 8 (native, measured on iOS against UITextField), also where the box has
    // room beside the text (an outlined field)
    function test_iosLongPressScrollsFromAbout15() {
        const stage = createStage(Theme.IOS);
        const field = stage.narrow;
        field.border = TextField.Outline;
        const input = field.inputItem;
        field.forceActiveFocus();
        field.cursorPosition = 0;
        wait(0);
        const right = field.mapToItem(null, field.width, 0).x;
        verify(right > input.mapToItem(null, input.width, 0).x + 8, "room beside the text");
        const word = field.positionToRectangle(2);
        const at = input.mapToItem(null, word.x + 1, input.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        testCase.moveAlong(at, Qt.point(right + 8, at.y), 10);
        const shown = field.cursorPosition;
        wait(500);
        compare(field.cursorPosition, shown);
        testCase.moveTo(right + 15, at.y);
        tryVerify(() => field.cursorPosition > shown, 1000);
        testCase.lift(right + 15, at.y);
    }

    // The scrolling of a field of one line goes by the wall clock: 150 a second of the time
    // that has passed, whatever the frames took
    function test_iosLineSpeedOnTheWallClock() {
        const stage = createStage(Theme.IOS);
        const field = stage.narrow;
        const input = field.inputItem;
        field.forceActiveFocus();
        field.cursorPosition = 0;
        wait(0);
        const word = field.positionToRectangle(2);
        const at = input.mapToItem(null, word.x + 1, input.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        const right = field.mapToItem(null, field.width, 0).x + 15;
        testCase.moveAlong(at, Qt.point(right, at.y), 10);
        wait(200);
        const before = field.cursorPosition;
        const started = Date.now();
        wait(1000);
        const after = field.cursorPosition;
        const seconds = (Date.now() - started) / 1000;
        metrics.font = field.font;
        metrics.text = field.text.substring(before, after);
        const speed = metrics.advanceWidth / seconds;
        verify(speed > 150 * 0.85 && speed < 150 * 1.15, "scrolled " + speed + " a second");
        testCase.lift(right, at.y);
    }

    TextMetrics {
        id: metrics
    }

    component Stage: Item {
        property alias narrow: narrow
        property alias page: page
        property alias lines: lines
        property alias short: short

        anchors.fill: parent

        TextField {
            id: narrow

            x: 20
            y: 20
            width: 150
            text: "alpha beta gamma delta epsilon zeta eta theta"
        }

        MultilineTextField {
            id: short

            x: 200
            y: 20
            width: 180
            maxLines: 2
            text: "line one\nline two\nline three\nline four\nline five\nline six\nline seven\nline eight\nline nine\nline ten\nline eleven\nline twelve\nline thirteen\nline fourteen\nline fifteen\nline sixteen\nline seventeen\nline eighteen\nline nineteen\nline twenty"
        }

        Flickable {
            id: page

            y: 120
            width: 400
            height: 200
            contentHeight: lines.height + 400
            clip: true

            MultilineTextField {
                id: lines

                x: 20
                y: 40
                width: 300
                text: "one\ntwo\nthree\nfour\nfive\nsix\nseven\neight\nnine\nten\neleven\ntwelve"
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
