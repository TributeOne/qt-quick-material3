// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Theme.selectionLook: MaterialLook gives a selection with Theme.StyleControls the Material
// parts on every platform (the drop handles, the toolbar, the magnifier, the desktop menu),
// while what a touch or a mouse does on the text follows Theme.platform as before.
TestCase {
    id: testCase

    readonly property string words: "alpha beta gamma delta"

    property bool activationLost: false

    name: "SelectionLook"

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

    function createStage(platform: int): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.selectionControls = Theme.StyleControls;
        stage.Theme.selectionLook = Theme.MaterialLook;
        stage.Theme.brightness = Theme.Light;
        return stage;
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

    // On iOS a double tap selects the word with the Material drop handles and the Material
    // toolbar, and a tap on the cursor shows that toolbar with the Material labels
    function test_iosDoubleTap() {
        const stage = createStage(Theme.IOS);
        const field = stage.field;
        testCase.selectBeta(field);
        const handles = field.selectionHandles;
        verify(handles.startHandle && handles.endHandle);
        compare(handles.startHandle.cupertino, false);
        compare(handles.endHandle.cupertino, false);
        verify(handles.toolbar as TextSelectionToolbar, "the Material toolbar");
        verify(!(handles.toolbar instanceof CupertinoTextSelectionToolbar));
        // a tap on the cursor turns the toolbar of the cursor on, as on iOS
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        const end = testCase.middleOf(field, 10);
        testCase.tap(field, end.x, end.y);
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        compare(field.cursorPosition, 10);
        testCase.tap(field, end.x, end.y);
        verify(handles.toolbar as TextSelectionToolbar);
        verify(handles.labels.indexOf("Select all") >= 0, handles.labels.join(", "));
    }

    // On iOS the drag of a handle shows the Material magnifier
    function test_iosHandleDragMagnifier() {
        const stage = createStage(Theme.IOS);
        const field = stage.field;
        testCase.selectBeta(field);
        const handle = field.endHandleItem;
        const from = handle.mapToItem(null, handle.width / 2, handle.height / 2);
        testCase.press(from.x, from.y);
        testCase.moveAlong(from, Qt.point(from.x + 40, from.y));
        verify(field.selectionHandles.magnifier as TextMagnifier, "the Material magnifier");
        verify(!(field.selectionHandles.magnifier instanceof CupertinoTextMagnifier));
        testCase.lift(from.x + 40, from.y);
    }

    // On iOS a long press in a field that can be edited goes the cursor's way, with the focus
    // and from another field that had it: no word is selected, so a letter typed after it
    // replaces nothing
    function test_iosLongPressKeepsTheCursorWay_data(): list<var> {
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

    function test_iosLongPressKeepsTheCursorWay(row: var) {
        const stage = createStage(Theme.IOS);
        const field = stage.field;
        if (row.focused)
            field.forceActiveFocus();
        else
            stage.other.forceActiveFocus();
        const at = testCase.holdAt(field, 8);
        verify(field.activeFocus);
        compare(field.selectedText, "");
        testCase.lift(at.x, at.y);
        wait(0);
        compare(field.selectedText, "");
        compare(field.cursorPosition, 8);
        keyClick(Qt.Key_X);
        compare(field.text, testCase.words.slice(0, 8) + "x" + testCase.words.slice(8));
    }

    // A long press at a position of a field of several lines, held
    function holdInLines(field: MultilineTextField, position: int): point {
        const edit = field.editor;
        const box = edit.positionToRectangle(position);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        return at;
    }

    // On iOS a long press in a field of several lines that can be edited goes the cursor's way
    // also without the focus, in either look, as UITextView's (native, measured on iOS against
    // UITextView): resting or moving, it selects no word and shows no menu after the release
    function test_iosUnfocusedLinesLongPress_data(): list<var> {
        return [
            {
                "tag": "platform look, resting",
                "look": Theme.PlatformLook,
                "moving": false
            },
            {
                "tag": "platform look, moving",
                "look": Theme.PlatformLook,
                "moving": true
            },
            {
                "tag": "Material look, resting",
                "look": Theme.MaterialLook,
                "moving": false
            },
            {
                "tag": "Material look, moving",
                "look": Theme.MaterialLook,
                "moving": true
            }
        ];
    }

    function test_iosUnfocusedLinesLongPress(row: var) {
        const stage = createStage(Theme.IOS);
        stage.Theme.selectionLook = row.look;
        stage.Theme.selectionMenu = stage.menu;
        const field = stage.lines;
        const edit = field.editor;
        stage.other.forceActiveFocus();
        const at = testCase.holdInLines(field, 8);
        verify(edit.activeFocus);
        compare(edit.selectedText, "");
        compare(edit.cursorPosition, 8);
        let end = at;
        if (row.moving) {
            const box = edit.positionToRectangle(14);
            end = Qt.point(edit.mapToItem(null, box.x + 1, 0).x, at.y);
            testCase.moveAlong(at, end);
        }
        testCase.lift(end.x, end.y);
        wait(0);
        compare(edit.selectedText, "");
        compare(edit.cursorPosition, row.moving ? 14 : 8);
        compare(field.selectionHandles.toolbarShowing, false);
        compare(stage.menu.calls, 0);
    }

    // On iOS the release of a long press that went the cursor's way in a field of several lines
    // that had the focus shows the menu, resting or moving, as UITextView's: the system's under
    // the platform look, the Material toolbar under the Material look; a field of one line
    // shows none, as UITextField's (native, measured on iOS against UITextView and UITextField)
    function test_iosFocusedLongPressMenu_data(): list<var> {
        const rows = [];
        for (const look of [Theme.PlatformLook, Theme.MaterialLook]) {
            for (const lines of [true, false]) {
                for (const moving of [false, true]) {
                    rows.push({
                        "tag": (look === Theme.PlatformLook ? "platform look" : "Material look") + (lines ? ", several lines" : ", one line") + (moving ? ", moving" : ", resting"),
                        "look": look,
                        "lines": lines,
                        "moving": moving
                    });
                }
            }
        }
        return rows;
    }

    function test_iosFocusedLongPressMenu(row: var) {
        const stage = createStage(Theme.IOS);
        stage.Theme.selectionLook = row.look;
        stage.Theme.selectionMenu = stage.menu;
        let at = Qt.point(0, 0);
        let gamma = 0;
        if (row.lines) {
            const edit = stage.lines.editor;
            edit.forceActiveFocus();
            at = testCase.holdInLines(stage.lines, 8);
            gamma = edit.mapToItem(null, edit.positionToRectangle(14).x + 1, 0).x;
        } else {
            stage.field.forceActiveFocus();
            at = testCase.holdAt(stage.field, 8);
            gamma = testCase.sceneOf(stage.field, 14).x + 1;
        }
        const end = row.moving ? Qt.point(gamma, at.y) : at;
        if (row.moving)
            testCase.moveAlong(at, end);
        testCase.lift(end.x, end.y);
        wait(0);
        const handles = row.lines ? stage.lines.selectionHandles : stage.field.selectionHandles;
        compare(handles.selectedText, "");
        compare(handles.cursorPosition(), row.moving ? 14 : 8);
        compare(handles.toolbarShowing, row.lines);
        if (row.look === Theme.PlatformLook) {
            compare(stage.menu.calls, row.lines ? 1 : 0);
        } else {
            compare(stage.menu.calls, 0);
            compare(handles.toolbar !== null && handles.toolbar instanceof TextSelectionToolbar, row.lines);
        }
    }

    // On iOS the tools of the system's menu and loupe are not asked: the Material parts show
    function test_iosNoSystemParts() {
        const stage = createStage(Theme.IOS);
        stage.Theme.selectionMenu = stage.menu;
        stage.Theme.selectionLoupe = stage.loupe;
        const field = stage.field;
        testCase.selectBeta(field);
        verify(field.selectionHandles.toolbar as TextSelectionToolbar);
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        field.forceActiveFocus();
        const at = testCase.holdAt(field, 14);
        verify(field.selectionHandles.magnifier as TextMagnifier);
        testCase.lift(at.x, at.y);
        compare(stage.menu.calls, 0);
        compare(stage.loupe.calls, 0);
    }

    // On macOS a secondary click shows the Material desktop menu; the mouse's rules stay: one
    // beside a selection selects the word there
    function test_macDesktopMenu() {
        const stage = createStage(Theme.MacOS);
        const field = stage.field;
        field.forceActiveFocus();
        field.select(6, 10);
        const at = testCase.middleOf(field, 13);
        mouseClick(field, at.x, at.y, Qt.RightButton);
        wait(0);
        compare(field.selectedText, "gamma");
        const menu = field.selectionHandles.toolbar;
        verify(menu as DesktopTextSelectionToolbar, "the Material desktop menu");
        verify(!(menu instanceof CupertinoDesktopTextSelectionToolbar));
    }

    // The tools of the system's parts, as their headers have them, counting the calls
    component Tool: QtObject {
        property bool supported: true
        property int calls: 0

        signal triggered(string action, string text)
        signal closed

        function show(item: Item, rect: rect, actions: list<string>, text: string): bool {
            calls += 1;
            return true;
        }

        function hide() {
            calls += 1;
        }

        function begin(item: Item, point: point, caret: rect, tracksCaret: bool): bool {
            calls += 1;
            return true;
        }

        function move(point: point, caret: rect, tracksCaret: bool) {
            calls += 1;
        }

        function end() {
            calls += 1;
        }
    }

    component Stage: Item {
        property alias field: field
        property alias other: other
        property alias lines: lines
        property alias menu: menu
        property alias loupe: loupe

        anchors.fill: parent

        Tool {
            id: menu
        }

        Tool {
            id: loupe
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
            text: "alpha beta gamma\nTwo\nThree words"
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
