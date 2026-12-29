// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The selection on macOS with Theme.StyleControls (decision 0024): the mouse as the source's
// macOS branches have it (flutter: widgets/text_selection.dart), the context menu of cupertino_ui
// (desktop_text_selection_toolbar.dart) or the system's of a tool (Theme.selectionMenu), and the
// text scrolling while a mouse's drag is beyond the field's edge.
TestCase {
    id: testCase

    readonly property string words: "alpha beta gamma delta"

    name: "MacosSelection"
    width: 400
    height: 400

    function init() {
        // a click of the test before is no first click of a double one
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
    }

    function createStage(): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.MacOS;
        stage.Theme.selectionControls = Theme.StyleControls;
        return stage;
    }

    // Where a position is in the middle of its line, in the field
    function middleOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return Qt.point(input.x + field.positionToRectangle(position).x + 1, input.y + input.height / 2);
    }

    // A press with Shift goes on from the selection's anchor, also to the other side of it
    // (native, measured on macOS against NSTextField), where the source expands from the end
    // that is farther from the press (text_selection.dart:2311-2331, :2508-2518)
    function test_shiftClickExpands() {
        const stage = createStage();
        const field = stage.field;
        field.forceActiveFocus();
        field.select(6, 10);
        const at = testCase.middleOf(field, 2);
        mouseClick(field, at.x - 1, at.y, Qt.LeftButton, Qt.ShiftModifier);
        wait(0);
        compare(field.selectionStart, 2);
        compare(field.selectionEnd, 6);
    }

    // In a field without the focus it expands from the start of the text (:2508-2512)
    function test_shiftClickWithoutFocus() {
        const stage = createStage();
        const field = stage.field;
        stage.other.forceActiveFocus();
        field.cursorPosition = 16;
        const at = testCase.middleOf(field, 8);
        mouseClick(field, at.x - 1, at.y, Qt.LeftButton, Qt.ShiftModifier);
        wait(0);
        compare(field.selectionStart, 0);
        compare(field.selectionEnd, 8);
    }

    // A drag that goes on from a double click: tst_mouseselection.cpp

    // A secondary click shows cupertino_ui's menu at the pointer: 222 wide, a padding of 6
    // (desktop_text_selection_toolbar.dart:12-20)
    function test_menu() {
        const stage = createStage();
        const field = stage.field;
        field.forceActiveFocus();
        // in the selection, which stays
        field.select(6, 10);
        const at = testCase.middleOf(field, 8);
        mouseClick(field, at.x, at.y, Qt.RightButton);
        wait(0);
        const menu = field.selectionHandles.toolbar as CupertinoDesktopTextSelectionToolbar;
        verify(menu, "cupertino_ui's desktop menu");
        compare(menu.width, 222);
        const button = menu.buttonAt(0);
        verify(button);
        fuzzyCompare(button.mapToItem(menu, 0, 0).x, 6, 0.001);
        fuzzyCompare(button.mapToItem(menu, 0, 0).y, 6, 0.001);
        // its top left 1 right of the pointer (native, measured on macOS against NSTextField)
        const corner = menu.mapToItem(field, 0, 0);
        fuzzyCompare(corner.x, at.x + 1, 0.5);
        fuzzyCompare(corner.y, at.y, 0.5);
    }

    // The row under the pointer has the colors set for the field, not the window's
    function test_menuTakesTheFieldsOverrides() {
        const stage = createStage();
        stage.Theme.colorSchemeOverrides = {
            primary: "#ff007aff",
            onPrimary: "#ffffeecc"
        };
        const field = stage.field;
        field.forceActiveFocus();
        // in the selection, as in test_menu
        field.select(6, 10);
        const at = testCase.middleOf(field, 8);
        mouseClick(field, at.x, at.y, Qt.RightButton);
        wait(0);
        const menu = field.selectionHandles.toolbar as CupertinoDesktopTextSelectionToolbar;
        verify(menu, "cupertino_ui's desktop menu");
        const button = menu.buttonAt(0);
        verify(button);
        mouseMove(button, button.width / 2, button.height / 2);
        tryCompare(button, "hoveredByMouse", true);
        const row = button.background as Rectangle;
        const label = button.contentItem as Text;
        verify(Qt.colorEqual(row.color, "#ff007aff"), row.color);
        verify(Qt.colorEqual(label.color, "#ffffeecc"), label.color);
    }

    // A secondary click outside the selection selects the word there (text_selection.dart:
    // 2266-2280); a finger's double tap shows the menu at the middle of the selection's top,
    // without handles (text_selection_toolbar_anchors.dart:26-35)
    function test_menuOutsideAndFinger() {
        const stage = createStage();
        const field = stage.field;
        field.forceActiveFocus();
        field.select(6, 10);
        const other = testCase.middleOf(field, 13);
        mouseClick(field, other.x, other.y, Qt.RightButton);
        wait(0);
        compare(field.selectedText, "gamma");
        verify(field.selectionHandles.toolbar as CupertinoDesktopTextSelectionToolbar);
        mouseClick(field, other.x, other.y);
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        const touch = touchEvent(field);
        touch.press(0, field, other.x, other.y).commit();
        touch.release(0, field, other.x, other.y).commit();
        wait(50);
        touch.press(0, field, other.x, other.y).commit();
        touch.release(0, field, other.x, other.y).commit();
        wait(0);
        compare(field.selectedText, "gamma");
        const menu = field.selectionHandles.toolbar as CupertinoDesktopTextSelectionToolbar;
        verify(menu);
        compare(field.startHandleItem, null);
        const selection = field.selectionItem;
        const anchor = selection.mapToItem(menu.parent, selection.width / 2, 0);
        fuzzyCompare(menu.x, anchor.x, 0.01);
        fuzzyCompare(menu.y, anchor.y, 0.01);
    }

    // With a tool's menu that is supported, it shows instead, at the pointer, also for a text
    // that cannot be edited, as NSTextView's context menu does
    function test_menuHook() {
        const stage = createStage();
        stage.Theme.selectionMenu = stage.menu;
        const field = stage.readOnly;
        const at = testCase.middleOf(field, 8);
        mouseClick(field, at.x, at.y, Qt.RightButton);
        wait(0);
        compare(field.selectionHandles.toolbar, null);
        compare(stage.menu.calls.join(" "), "show");
        compare(stage.menu.lastItem, field);
        fuzzyCompare(stage.menu.lastRect.x, at.x, 0.5);
        fuzzyCompare(stage.menu.lastRect.y, at.y, 0.5);
        compare(stage.menu.lastRect.width, 0);
        compare(stage.menu.lastActions.join(","), field.selectionHandles.actions.join(","));
    }

    // A mouse's drag held beyond the field's edge goes on scrolling the text (native to be
    // measured; the source scrolls only as far as the mouse moves)
    function test_dragScrollsWhileHeld() {
        const stage = createStage();
        const field = stage.narrow;
        const input = field.inputItem;
        field.forceActiveFocus();
        field.cursorPosition = 0;
        wait(0);
        const at = Qt.point(input.x + 2, input.y + input.height / 2);
        const right = input.x + input.width;
        mousePress(field, at.x, at.y);
        for (let i = 1; i <= 10; ++i)
            mouseMove(field, at.x + (right + 4 - at.x) * i / 10, at.y);
        const before = field.selectionEnd;
        wait(500);
        verify(field.selectionEnd > before, "on from " + before + " to " + field.selectionEnd);
        mouseRelease(field, right + 4, at.y);
    }

    // A secondary click in a field of one line: without the focus it selects all its text, with
    // the focus and only a cursor it leaves the cursor, beside a selection it selects the word
    // (native, measured on macOS against NSTextField); a text of several lines selects the word
    function test_secondaryClickInAField() {
        const stage = createStage();
        const field = stage.field;
        stage.other.forceActiveFocus();
        let at = testCase.middleOf(field, 8);
        mouseClick(field, at.x, at.y, Qt.RightButton);
        wait(0);
        compare(field.selectedText, testCase.words);
        field.cursorPosition = 2;
        at = testCase.middleOf(field, 14);
        mouseClick(field, at.x, at.y, Qt.RightButton);
        wait(0);
        compare(field.selectionStart, 2);
        compare(field.selectionEnd, 2);
    }

    // A mouse's drag held beyond a field of one line scrolls on steadily, about 78 a second at
    // 5 outside, and goes to the text's end at once far beyond it (native, measured on macOS
    // against NSTextField)
    function test_dragScrollSpeed() {
        const stage = createStage();
        const field = stage.long;
        const input = field.inputItem;
        field.forceActiveFocus();
        field.cursorPosition = 0;
        wait(0);
        const at = Qt.point(input.x + 2, input.y + input.height / 2);
        const right = input.x + input.width;
        mousePress(field, at.x, at.y);
        for (let i = 1; i <= 10; ++i)
            mouseMove(field, at.x + (right + 5 - at.x) * i / 10, at.y);
        wait(200);
        const before = field.selectionEnd;
        const started = Date.now();
        wait(1000);
        const after = field.selectionEnd;
        const seconds = (Date.now() - started) / 1000;
        metrics.font = field.font;
        metrics.text = field.text.substring(before, after);
        const speed = metrics.advanceWidth / seconds;
        verify(speed > 78 * 0.8 && speed < 78 * 1.2, "scrolled " + speed + " a second");
        mouseMove(field, right + 40, at.y);
        wait(50);
        compare(field.selectionEnd, field.length);
        mouseRelease(field, right + 40, at.y);
    }

    // A mouse's drag held beyond the visible edge of a field of several lines (its container,
    // background) scrolls its text by pixels, at once and then every 0.1 s by 1 more than the
    // mouse is beyond that edge, the same at the top and at the bottom; on the field's padding
    // between that edge and the text it scrolls nothing. The moves scroll no lines by
    // themselves, and the selection's end stays under the mouse (native, measured on macOS
    // against NSTextView, whose edge is that of its scroll view). The steps go by the time
    // given to autoScrollStep(), the frames' clock is held.
    function test_linesDragScrollByPixels_data(): list<var> {
        let rows = [];
        for (const beyond of [5, 20, 60]) {
            rows.push({
                "tag": "bottom " + beyond,
                "beyond": beyond,
                "up": false
            });
            rows.push({
                "tag": "top " + beyond,
                "beyond": beyond,
                "up": true
            });
        }
        // on the padding, halfway between the text's edge and the field's
        rows.push({
            "tag": "bottom padding",
            "beyond": -0.5,
            "up": false
        });
        rows.push({
            "tag": "top padding",
            "beyond": -0.5,
            "up": true
        });
        return rows;
    }

    function test_linesDragScrollByPixels(row: var) {
        const stage = createStage();
        const field = stage.lines;
        const edit = field.editor;
        const flick = field.flickable;
        const outline = field.background;
        const handles = field.selectionHandles;
        field.forceActiveFocus();
        edit.cursorPosition = row.up ? edit.length : 0;
        wait(50);
        const most = flick.contentHeight - flick.height;
        verify(most > 5 * 61 + 100, "room to scroll: " + most);
        // the end brought into view, which may take a moment
        tryVerify(() => Math.abs(flick.contentY - (row.up ? most : 0)) < 0.5, 1000, "at the start or the end: " + flick.contentY);
        handles.autoScroller.paused = true;
        // the field's edge in the viewport, and the padding between it and the text
        const edge = row.up ? flick.mapFromItem(outline, 0, 0).y : flick.mapFromItem(outline, 0, outline.height).y;
        const padding = row.up ? -edge : edge - flick.height;
        verify(padding >= 4, "padding between the text and the field's edge: " + padding);
        const beyond = row.beyond < 0 ? -row.beyond * padding : row.beyond;
        const y = row.beyond < 0 ? (row.up ? -padding * 0.5 : flick.height + padding * 0.5) : (row.up ? edge - beyond : edge + beyond);
        const from = flick.mapToItem(edit, flick.width / 2, flick.height / 2);
        const to = flick.mapToItem(edit, flick.width / 2, y);
        mousePress(edit, from.x, from.y);
        for (let i = 1; i <= 10; ++i)
            mouseMove(edit, from.x, from.y + (to.y - from.y) * i / 10);
        wait(50);
        const start = flick.contentY;
        fuzzyCompare(start, row.up ? most : 0, 0.5, "the moves scroll nothing by themselves");
        const way = row.beyond < 0 ? 0 : (row.up ? -1 : 1) * (row.beyond + 1);
        // a step at once
        handles.autoScrollStep(0.016);
        fuzzyCompare(flick.contentY, start + way, 0.01, "the first step");
        handles.autoScrollStep(0.08);
        fuzzyCompare(flick.contentY, start + way, 0.01, "no step before 0.1 s");
        // then one every 0.1 s
        handles.autoScrollStep(0.02);
        fuzzyCompare(flick.contentY, start + 2 * way, 0.01, "the second step");
        for (let i = 0; i < 3; ++i)
            handles.autoScrollStep(0.1);
        fuzzyCompare(flick.contentY, start + 5 * way, 0.01, "five steps");
        // the selection's end under the mouse
        const under = edit.mapFromItem(flick, flick.width / 2, y);
        compare(edit.cursorPosition, edit.positionAt(under.x, under.y));
        mouseRelease(edit, under.x, under.y);
        verify(!handles.autoScrolling);
    }

    TextMetrics {
        id: metrics
    }

    component Menu: QtObject {
        property bool supported: true
        property var calls: []
        property Item lastItem
        property rect lastRect
        property var lastActions: []

        signal triggered(string action, string text)
        signal closed

        function show(item: Item, rect: rect, actions: list<string>, text: string): bool {
            calls.push("show");
            lastItem = item;
            lastRect = rect;
            lastActions = actions;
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
        property alias narrow: narrow
        property alias long: long
        property alias menu: menu
        property alias lines: lines

        anchors.fill: parent

        Menu {
            id: menu
        }

        TextField {
            id: field

            x: 40
            y: 40
            width: 300
            text: testCase.words
        }

        TextField {
            id: other

            x: 40
            y: 120
            width: 300
        }

        TextField {
            id: readOnly

            x: 40
            y: 200
            width: 300
            readOnly: true
            text: testCase.words
        }

        TextField {
            id: narrow

            x: 40
            y: 280
            width: 150
            text: "alpha beta gamma delta epsilon zeta eta theta"
        }

        TextField {
            id: long

            x: 40
            y: 340
            width: 150
            text: "alpha beta gamma delta epsilon zeta eta theta iota kappa lambda mu nu xi omicron pi rho sigma tau upsilon phi chi psi omega"
        }

        // above the fields of one line, with room above and below it in the window
        MultilineTextField {
            id: lines

            x: 200
            y: 120
            width: 180
            maxLines: 4
            text: Array.from({
                length: 40
            }, (_, i) => "line " + (i + 1)).join("\n")
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
