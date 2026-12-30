// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's magnifier of a selection (TextMagnifier.qml) and the long press that goes on into a
// drag (TextSelectionHandles.qml): with Theme.StyleControls on Android and iOS, for a finger. The
// magnifier shows while a handle is dragged and while a long press is held (flutter:
// widgets/text_selection.dart:747-753, :2237-2247, :2792, :2859); where it stands is material_ui's
// TextMagnifier (magnifier.dart:177-304), its look material_ui's Magnifier (magnifier.dart:
// 341-452). A long press that moves selects word by word, or on iOS in a field with the focus moves
// the cursor (flutter: widgets/text_selection.dart:2808-2860).
TestCase {
    id: testCase

    readonly property string words: "alpha beta gamma delta"
    // magnifier.dart:365, :372
    readonly property size lensSize: Qt.size(77.37, 37.9)
    readonly property real shift: 22

    property bool activationLost: false
    // The places the lens of test_lineJump passed
    property list<real> passed
    property Item jumping: null

    function recordY() {
        const magnifier = testCase.magnifierOf(testCase.jumping);
        if (magnifier)
            testCase.passed.push(magnifier.y);
    }

    function init() {
        // a tap of the test before is no first tap of a double one
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createStage(platform: int, controls: int): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.selectionControls = controls;
        return stage;
    }

    // Where a position is in the middle of its line, to press there, in the field
    function middleOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return Qt.point(input.x + field.positionToRectangle(position).x + 1, input.y + input.height / 2);
    }

    // The x of a position and the middle of the line, in the scene
    function sceneOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return input.mapToItem(null, field.positionToRectangle(position).x, input.height / 2);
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

    // A finger pressed at a place of the scene and held, moved and lifted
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

    // In steps, from a place to another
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

    function magnifierOf(field: Item): TextMagnifier {
        return ((field as TextField)?.selectionHandles.magnifier ?? (field as MultilineTextField)?.selectionHandles.magnifier ?? null) as TextMagnifier;
    }

    // The lens in the scene
    function lensOf(field: Item): rect {
        const magnifier = testCase.magnifierOf(field);
        const corner = magnifier.lensItem.mapToItem(null, 0, 0);
        return Qt.rect(corner.x, corner.y, magnifier.lensItem.width, magnifier.lensItem.height);
    }

    // Until the lens's middle is on the finger at x, within the line
    function waitForLensAt(field: TextField, fingerX: real) {
        const start = testCase.sceneOf(field, 0).x;
        const end = testCase.sceneOf(field, field.length).x;
        const middle = Math.max(start, Math.min(fingerX, end));
        tryVerify(() => {
            const lens = testCase.lensOf(field);
            return Math.abs(lens.x + lens.width / 2 - middle) <= 0.5;
        }, 1000, "the lens on the finger");
    }

    // The point the lens magnifies, in the scene
    function focalOf(field: Item): point {
        const magnifier = testCase.magnifierOf(field);
        return magnifier.parent.mapToItem(null, magnifier.focalPoint);
    }

    // The middle of a handle, where the finger takes it, in the scene
    function handleCenter(handle: Item): point {
        return handle.mapToItem(null, handle.width / 2, handle.height / 2);
    }

    // The source's lens and where it stands for a finger at x, at a position's line, with the
    // focal point; inside the window (magnifier.dart:177-276)
    function expectAt(field: TextField, fingerX: real, position: int) {
        const line = testCase.sceneOf(field, position);
        const start = testCase.sceneOf(field, 0).x;
        const end = testCase.sceneOf(field, field.length).x;
        const lens = testCase.lensOf(field);
        fuzzyCompare(lens.width, testCase.lensSize.width, 0.001);
        fuzzyCompare(lens.height, testCase.lensSize.height, 0.001);
        // the middle on the finger, within the line (the touch of a test lands on a whole
        // pixel); the bottom 22 above the line's middle
        fuzzyCompare(lens.x + lens.width / 2, Math.max(start, Math.min(fingerX, end)), 0.5);
        fuzzyCompare(lens.y + lens.height + testCase.shift, line.y, 0.01);
        const focal = testCase.focalOf(field);
        fuzzyCompare(focal.y, line.y, 0.01);
        fuzzyCompare(focal.x, testCase.focalX(field, lens.x + lens.width / 2), 0.01);
    }

    // The focal point's x for a lens's middle: half of what it shows inside the field
    // (magnifier.dart:180-183, 245-260)
    function focalX(field: TextField, middle: real): real {
        const input = field.inputItem.mapToItem(null, 0, 0);
        const insets = testCase.lensSize.width / 2 / 1.25;
        return Math.max(input.x + insets, Math.min(middle, input.x + field.inputItem.width - insets));
    }

    // With the platform's controls nothing is magnified
    function test_platformControls() {
        const stage = createStage(Theme.Android, Theme.PlatformControls);
        const field = stage.field;
        const at = testCase.holdAt(field, 8);
        compare(testCase.magnifierOf(field), null);
        testCase.lift(at.x, at.y);
        compare(testCase.magnifierOf(field), null);
    }

    // The drag of a handle shows it once the drag has begun, where the finger is, and the
    // release takes it away (text_selection.dart:747-753, :1019-1041)
    function test_handleDrag_data(): list<var> {
        return [
            {
                "tag": "android",
                "platform": Theme.Android
            }
        ];
    }

    // iOS has cupertino_ui's magnifier: tst_cupertinoselection.qml
    function test_handleDrag(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.field;
        const word = testCase.middleOf(field, 8);
        testCase.doubleTap(field, word.x, word.y);
        compare(field.selectedText, "beta");
        const start = testCase.handleCenter(field.endHandleItem);
        testCase.press(start.x, start.y);
        // short of kTouchSlop from the drawn handle (TextSelectionHandle.qml)
        testCase.moveTo(start.x - 5, start.y);
        testCase.moveTo(start.x - 10, start.y);
        compare(testCase.magnifierOf(field), null);
        testCase.moveAlong(Qt.point(start.x - 10, start.y), Qt.point(start.x - 30, start.y));
        verify(testCase.magnifierOf(field));
        compare(field.selectionHandles.toolbar, null);
        // in a window Qt Quick hands a touch's moves on with the next frame: the lens follows
        // the last one then
        testCase.waitForLensAt(field, start.x - 30);
        testCase.expectAt(field, start.x - 30, field.selectionEnd);
        testCase.lift(start.x - 30, start.y);
        compare(testCase.magnifierOf(field), null);
    }

    // Fuchsia has the handles and no magnifier (magnifier.dart:57-61, flutter:
    // widgets/text_selection.dart:2237-2247), the desktop platforms neither
    function test_fuchsiaHandleDrag() {
        const stage = createStage(Theme.Fuchsia, Theme.StyleControls);
        const field = stage.field;
        const word = testCase.middleOf(field, 8);
        testCase.doubleTap(field, word.x, word.y);
        const start = testCase.handleCenter(field.endHandleItem);
        testCase.press(start.x, start.y);
        testCase.moveAlong(start, Qt.point(start.x - 30, start.y));
        compare(testCase.magnifierOf(field), null);
        testCase.lift(start.x - 30, start.y);
    }

    function test_noMagnifier_data(): list<var> {
        return [
            {
                "tag": "fuchsia",
                "platform": Theme.Fuchsia,
                "mouse": false
            },
            {
                "tag": "linux",
                "platform": Theme.Linux,
                "mouse": false
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS,
                "mouse": false
            },
            {
                "tag": "mouse",
                "platform": Theme.Android,
                "mouse": true
            }
        ];
    }

    function test_noMagnifier(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        if (row.mouse) {
            mousePress(field, place.x, place.y);
            wait(700);
            mouseMove(field, place.x + 40, place.y);
            compare(testCase.magnifierOf(field), null);
            mouseRelease(field, place.x + 40, place.y);
        } else {
            const at = testCase.holdAt(field, 8);
            compare(testCase.magnifierOf(field), null);
            testCase.moveAlong(at, Qt.point(at.x + 60, at.y));
            compare(testCase.magnifierOf(field), null);
            testCase.lift(at.x + 60, at.y);
        }
        compare(testCase.magnifierOf(field), null);
    }

    // A long press shows it at the finger, a move takes the selection on by whole words from the
    // word pressed first, also backwards, and the release takes it away and shows the toolbar
    // (text_selection.dart:2782-2792, :2847-2859, :2871-2876; rendering/editable.dart:2158-2184)
    function test_longPressDrag() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const at = testCase.holdAt(field, 8);
        compare(field.selectedText, "beta");
        verify(testCase.magnifierOf(field));
        testCase.expectAt(field, at.x, 8);
        const delta = testCase.sceneOf(field, 19);
        testCase.moveAlong(at, Qt.point(delta.x, at.y));
        compare(field.selectionStart, 6);
        compare(field.selectionEnd, 22);
        verify(field.startHandleItem);
        verify(field.endHandleItem);
        testCase.expectAt(field, delta.x, 19);
        const alpha = testCase.sceneOf(field, 2);
        testCase.moveAlong(Qt.point(delta.x, at.y), Qt.point(alpha.x, at.y));
        compare(field.selectedText, "alpha beta");
        testCase.lift(alpha.x, at.y);
        compare(testCase.magnifierOf(field), null);
        compare(field.selectedText, "alpha beta");
        verify(field.selectionHandles.toolbar);
    }

    // A long press that only selects: the release takes the magnifier away at once, and the
    // toolbar comes (text_selection.dart:2871-2876, :2962-2966)
    function test_longPressRelease() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const at = testCase.holdAt(field, 8);
        compare(field.selectedText, "beta");
        verify(testCase.magnifierOf(field));
        testCase.lift(at.x, at.y);
        compare(testCase.magnifierOf(field), null);
        compare(field.selectedText, "beta");
        verify(field.selectionHandles.toolbar);
    }

    // The lens goes at once, as the source removes its overlay entry, not when its item is
    // deleted later: a picture taken before the event loop deletes it must not show it
    function test_lensGoesAtOnce() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const at = testCase.holdAt(field, 8);
        const lens = testCase.magnifierOf(field);
        verify(lens);
        field.selectionHandles.released();
        verify(!lens.visible, "hidden in the same turn of the event loop");
        testCase.lift(at.x, at.y);
    }

    // A field that goes while a long press holds, or right after one, takes the magnifier, the
    // handles and the toolbar with it, whether it goes alone or with the item it was made in: none
    // of them stays in the window, and none asks anything of the field that is gone
    function test_goesWithTheField_data(): list<var> {
        const rows = [];
        for (const platform of [
            {
                "tag": "android",
                "value": Theme.Android
            },
            {
                "tag": "ios",
                "value": Theme.IOS
            }
        ]) {
            for (const lifted of [false, true]) {
                for (const alone of [false, true]) {
                    rows.push({
                        "tag": `${platform.tag}, ${lifted ? "after" : "during"} the press, ${alone ? "alone" : "with its item"}`,
                        "platform": platform.value,
                        "lifted": lifted,
                        "alone": alone
                    });
                }
            }
        }
        return rows;
    }

    function test_goesWithTheField(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        // not declared in the item, but made in it later, as a Loader does
        const field = fieldComponent.createObject(stage) as TextField;
        verify(field);
        const overlay = field.T.Overlay.overlay;
        const itemsOfWindow = () => Array.from(overlay.parent.children).concat(Array.from(overlay.children));
        const before = itemsOfWindow();
        const at = testCase.holdAt(field, 8);
        const magnifier = field.selectionHandles.magnifier;
        verify(magnifier);
        verify(itemsOfWindow().includes(magnifier));
        if (row.lifted)
            testCase.lift(at.x, at.y);
        failOnWarning(/.?/);
        if (row.alone)
            field.destroy();
        else
            stage.destroy();
        tryVerify(() => itemsOfWindow().every(item => before.includes(item)), 2000, "something of the field is left in the window");
        if (!row.lifted)
            testCase.lift(at.x, at.y);
    }

    // On iOS a long press in a field with the focus moves the cursor, and without the focus it
    // selects words (text_selection.dart:2822-2846)
    function test_iosLongPressDrag() {
        const stage = createStage(Theme.IOS, Theme.StyleControls);
        const field = stage.field;
        field.forceActiveFocus();
        let at = testCase.holdAt(field, 8);
        compare(field.cursorPosition, 8);
        verify(field.selectionHandles.magnifier as CupertinoTextMagnifier);
        const gamma = testCase.sceneOf(field, 13);
        testCase.moveAlong(at, Qt.point(gamma.x + 1, at.y));
        compare(field.selectedText, "");
        compare(field.cursorPosition, 13);
        testCase.lift(gamma.x + 1, at.y);
        compare(field.cursorPosition, 13);
        compare(field.selectionHandles.magnifier, null);
        // a field that can only be read: word by word
        stage.other.forceActiveFocus();
        field.readOnly = true;
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        at = testCase.holdAt(field, 8);
        compare(field.selectedText, "beta");
        testCase.moveAlong(at, Qt.point(gamma.x + 1, at.y));
        compare(field.selectedText, "beta gamma");
        testCase.lift(gamma.x + 1, at.y);
    }

    // What the cursor delegate of a field draws
    function caretOf(field: TextField): Rectangle {
        for (let i = 0; i < field.children.length; ++i) {
            const child = field.children[i];
            if (child instanceof TextFieldCursor)
                return (child as TextFieldCursor).caretItem as Rectangle;
        }
        return null;
    }

    // The floating cursor in the field's line (inputItem), or a null rect
    function floatingOf(field: TextField): rect {
        const item = field.selectionHandles.floatingCursorItem;
        if (!item)
            return Qt.rect(0, 0, 0, 0);
        const corner = item.mapToItem(field.inputItem, 0, 0);
        return Qt.rect(corner.x, corner.y, item.width, item.height);
    }

    // On iOS a long press in a field of one line with the focus moves the cursor along the line
    // with the finger, the loupe's phase, and never floats a cursor: the line cannot change
    // (native, measured on iOS against UITextView; decision 0024; the floating cursor of a
    // text of several lines is in tst_cupertinoselection.qml)
    function test_floatingCursor() {
        const stage = createStage(Theme.IOS, Theme.StyleControls);
        const field = stage.field;
        field.forceActiveFocus();
        const at = testCase.holdAt(field, 8);
        compare(field.selectionHandles.floatingCursorItem, null);
        const gamma = testCase.sceneOf(field, 13);
        testCase.moveAlong(at, Qt.point(gamma.x + 1, at.y + 60));
        compare(field.selectionHandles.floatingCursorItem, null);
        compare(field.cursorPosition, 13);
        verify(field.selectionHandles.magnifier);
        testCase.lift(gamma.x + 1, at.y + 60);
        compare(field.selectionHandles.floatingCursorItem, null);
        compare(field.cursorPosition, 13);
    }

    // Only there: not on Android, not without the focus
    function test_noFloatingCursor() {
        let stage = createStage(Theme.Android, Theme.StyleControls);
        stage.field.forceActiveFocus();
        let at = testCase.holdAt(stage.field, 8);
        compare(stage.field.selectionHandles.floatingCursorItem, null);
        testCase.lift(at.x, at.y);
        stage = createStage(Theme.IOS, Theme.StyleControls);
        // a field that can only be read, where a long press selects the word
        stage.field.readOnly = true;
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        at = testCase.holdAt(stage.field, 8);
        compare(stage.field.selectedText, "beta");
        compare(stage.field.selectionHandles.floatingCursorItem, null);
        testCase.lift(at.x, at.y);
    }

    // It stays in the window: at its top and left edges the lens is pushed in, and the point it
    // magnifies stays at the line's middle and at least half of what it shows inside the field
    // (magnifier.dart:234-276)
    function test_inTheWindow() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.corner;
        const at = testCase.holdAt(field, 1);
        verify(testCase.magnifierOf(field));
        const lens = testCase.lensOf(field);
        fuzzyCompare(lens.x, 0, 0.01);
        fuzzyCompare(lens.y, 0, 0.01);
        const focal = testCase.focalOf(field);
        fuzzyCompare(focal.y, testCase.sceneOf(field, 1).y, 0.01);
        fuzzyCompare(focal.x, testCase.focalX(field, lens.width / 2), 0.01);
        testCase.lift(at.x, at.y);
        // at the start of a line that does not touch the window's edge the lens is on the
        // finger, and the focal point is kept inside the field
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        const start = testCase.holdAt(stage.field, 0);
        const middle = testCase.lensOf(stage.field).x + testCase.lensSize.width / 2;
        const input = stage.field.inputItem.mapToItem(null, 0, 0);
        verify(middle < input.x + testCase.lensSize.width / 2 / 1.25, middle);
        fuzzyCompare(testCase.focalOf(stage.field).x, input.x + testCase.lensSize.width / 2 / 1.25, 0.01);
        testCase.lift(start.x, start.y);
        // near the window's right edge the lens is pushed in, and the focal point stays half of
        // what the lens shows inside the field's right (magnifier.dart:237-266)
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        const right = stage.atRight;
        const window = testCase.Window.window;
        // 20 short of it: a field that reaches the edge has the lens pushed in by more than the
        // focal point is kept inside it
        right.x = stage.mapFromItem(null, window.width, 0).x - 20 - right.width;
        // the end of the text at the right of the line
        right.forceActiveFocus();
        right.cursorPosition = right.length;
        wait(0);
        verify(right.contentWidth > right.inputItem.width, right.contentWidth);
        const end = testCase.holdAt(right, right.length - 1);
        verify(testCase.magnifierOf(right));
        const edge = testCase.lensOf(right);
        fuzzyCompare(edge.x + edge.width, window.width, 0.01);
        const line = right.inputItem.mapToItem(null, right.inputItem.width, 0);
        verify(edge.x + edge.width / 2 > line.x - testCase.lensSize.width / 2 / 1.25, edge.x);
        fuzzyCompare(testCase.focalOf(right).x, line.x - testCase.lensSize.width / 2 / 1.25, 0.01);
        testCase.lift(end.x, end.y);
    }

    // A jump to another line moves it in 70 ms, a move along the line at once (magnifier.dart:
    // 68, :278-326). The long press keeps the finger: the field's Flickable does not scroll.
    function test_lineJump() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.multiline;
        const edit = field.editor;
        const box = edit.positionToRectangle(2);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        testCase.jumping = field;
        const firstY = magnifier.y;
        // the style's line, as the field has it
        const lineHeight = field.selectionHandles.lineHeight;
        // every y the lens passes, to see it between the two lines
        testCase.passed = [];
        magnifier.yChanged.connect(testCase.recordY);
        testCase.moveAlong(at, Qt.point(at.x, at.y + lineHeight));
        compare(field.flickable.contentY, 0);
        tryCompare(magnifier, "y", firstY + lineHeight, 500);
        magnifier.yChanged.disconnect(testCase.recordY);
        verify(testCase.passed.some(y => y > firstY && y < firstY + lineHeight), "the jump is animated: " + testCase.passed);
        compare(edit.selectedText, "line one\nline");
        wait(100);
        const x = magnifier.x;
        testCase.moveTo(at.x + 30, at.y + lineHeight);
        fuzzyCompare(magnifier.x, x + 30, 0.01);
        testCase.lift(at.x + 30, at.y + lineHeight);
        compare(testCase.magnifierOf(field), null);
    }

    // The lens hides while the finger is further from either end of the line than half of what
    // it shows, (77.37 / 2) / 1.25 = 30.948, and shows again when the finger comes back; the
    // magnifier stays, and the toolbar away (magnifier.dart:180-207, :308-310)
    function test_hidesPastTheLineEnds_data(): list<var> {
        return [
            {
                "tag": "end",
                "position": 22,
                "direction": 1
            },
            {
                "tag": "start",
                "position": 0,
                "direction": -1
            }
        ];
    }

    function test_hidesPastTheLineEnds(row: var) {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const at = testCase.holdAt(field, 8);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        verify(magnifier.visible);
        verify(magnifier.lensItem);
        const end = testCase.sceneOf(field, row.position).x;
        // 30 past the end: the lens stands at the end of the line
        const near = Qt.point(end + row.direction * 30, at.y);
        testCase.moveAlong(at, near);
        verify(magnifier.visible, "30 past the line's end");
        testCase.waitForLensAt(field, near.x);
        fuzzyCompare(testCase.lensOf(field).x + testCase.lensSize.width / 2, end, 0.5);
        // 32 past it: hidden, and still there
        const far = Qt.point(end + row.direction * 32, at.y);
        testCase.moveTo(far.x, far.y);
        tryCompare(magnifier, "visible", false, 1000, "32 past the line's end");
        compare(magnifier.shown, false);
        compare(magnifier.lensItem, null);
        compare(testCase.magnifierOf(field), magnifier);
        compare(field.selectionHandles.toolbar, null);
        // further out it stays hidden
        testCase.moveTo(far.x + row.direction * 20, far.y);
        compare(magnifier.visible, false);
        // back: shown again, at the end of the line
        testCase.moveTo(near.x, near.y);
        tryCompare(magnifier, "visible", true, 1000, "back at 30 past the line's end");
        compare(magnifier.shown, true);
        compare(magnifier.lensItem, magnifier);
        testCase.waitForLensAt(field, near.x);
        testCase.expectAt(field, near.x, row.position);
        // hidden when the finger is lifted: it goes as ever
        testCase.moveTo(far.x, far.y);
        tryCompare(magnifier, "visible", false);
        testCase.lift(far.x, far.y);
        compare(testCase.magnifierOf(field), null);
        verify(field.selectionHandles.toolbar);
    }

    // A lens that was hidden appears where it belongs at once, on another line too: the jump
    // between the lines is not animated then (magnifier.dart:193-195, :280-284)
    function test_reappearsWithoutTheJump() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.multiline;
        const edit = field.editor;
        const box = edit.positionToRectangle(2);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        testCase.press(at.x, at.y);
        wait(700);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        const firstY = magnifier.y;
        const lineHeight = field.selectionHandles.lineHeight;
        // past the ends of both lines, "line one" and "line two"
        const firstEnd = edit.mapToItem(null, edit.positionToRectangle(8).x, 0).x;
        const secondEnd = edit.mapToItem(null, edit.positionToRectangle(17).x, 0).x;
        const far = Math.max(firstEnd, secondEnd) + 40;
        testCase.jumping = field;
        testCase.passed = [];
        magnifier.yChanged.connect(testCase.recordY);
        testCase.moveAlong(at, Qt.point(far, at.y));
        // down to the second line, out there, and back to its end
        testCase.moveAlong(Qt.point(far, at.y), Qt.point(far, at.y + lineHeight));
        compare(field.flickable.contentY, 0);
        testCase.moveTo(secondEnd + 10, at.y + lineHeight);
        tryCompare(magnifier, "y", firstY + lineHeight, 500);
        wait(100);
        magnifier.yChanged.disconnect(testCase.recordY);
        verify(!testCase.passed.some(y => y > firstY && y < firstY + lineHeight), "the jump is not animated: " + testCase.passed);
        verify(magnifier.visible);
        fuzzyCompare(testCase.lensOf(field).x + testCase.lensSize.width / 2, secondEnd, 0.5);
        // a jump of the lens that shows is animated as before
        testCase.passed = [];
        magnifier.yChanged.connect(testCase.recordY);
        testCase.moveAlong(Qt.point(secondEnd + 10, at.y + lineHeight), Qt.point(secondEnd + 10, at.y));
        tryCompare(magnifier, "y", firstY, 500);
        magnifier.yChanged.disconnect(testCase.recordY);
        verify(testCase.passed.some(y => y > firstY && y < firstY + lineHeight), "the jump is animated: " + testCase.passed);
        testCase.lift(secondEnd + 10, at.y);
        compare(testCase.magnifierOf(field), null);
    }

    // A lens that hides while it jumps to another line gives the jump up: it shows again where
    // it belongs at once, also within the 70 ms of the jump (magnifier.dart:193-195, :280-284).
    // place() as TextSelectionHandles calls it: the finger, the middle of the caret's line, the
    // line's ends, the field and the window.
    function test_hidingCancelsTheJump() {
        const magnifier = createTemporaryObject(bareComponent, testCase.parent) as TextMagnifier;
        verify(magnifier);
        const all = Qt.rect(0, 0, 400, 400);
        magnifier.place(Qt.point(100, 100), 100, 50, 200, all, all);
        compare(magnifier.shown, true);
        fuzzyCompare(magnifier.y, 100 - testCase.lensSize.height - testCase.shift, 0.001);
        // to another line: the jump begins
        magnifier.place(Qt.point(100, 130), 130, 50, 200, all, all);
        compare(magnifier.jumping, true);
        // more than 30.948 past the line's end at 200
        magnifier.place(Qt.point(232, 130), 130, 50, 200, all, all);
        compare(magnifier.shown, false);
        compare(magnifier.jumping, false);
        // back, on a third line, at once
        magnifier.place(Qt.point(120, 160), 160, 50, 200, all, all);
        compare(magnifier.shown, true);
        compare(magnifier.jumping, false);
        fuzzyCompare(magnifier.x, 120 - testCase.lensSize.width / 2, 0.001);
        fuzzyCompare(magnifier.y, 160 - testCase.lensSize.height - testCase.shift, 0.001);
        wait(100);
        fuzzyCompare(magnifier.x, 120 - testCase.lensSize.width / 2, 0.001);
        fuzzyCompare(magnifier.y, 160 - testCase.lensSize.height - testCase.shift, 0.001);
    }

    // A lens whose first place is past the line's end is hidden from the start and stands
    // nowhere yet; the finger that comes in shows it there at once (magnifier.dart:107-112,
    // :188-207, :282-284)
    function test_firstPlaceOutOfRange() {
        const magnifier = createTemporaryObject(bareComponent, testCase.parent) as TextMagnifier;
        verify(magnifier);
        compare(magnifier.shown, false);
        compare(magnifier.visible, false);
        compare(magnifier.lensItem, null);
        const all = Qt.rect(0, 0, 400, 400);
        magnifier.place(Qt.point(232, 100), 100, 50, 200, all, all);
        compare(magnifier.shown, false);
        compare(magnifier.visible, false);
        compare(magnifier.lensItem, null);
        compare(magnifier.placed, false);
        compare(magnifier.x, 0);
        compare(magnifier.y, 0);
        magnifier.place(Qt.point(230, 100), 100, 50, 200, all, all);
        compare(magnifier.shown, true);
        compare(magnifier.visible, true);
        compare(magnifier.lensItem, magnifier);
        compare(magnifier.placed, true);
        compare(magnifier.jumping, false);
        // at the line's end
        fuzzyCompare(magnifier.x, 200 - testCase.lensSize.width / 2, 0.001);
        fuzzyCompare(magnifier.y, 100 - testCase.lensSize.height - testCase.shift, 0.001);
    }

    // The ends are those of the line the finger is on: past the end of a short line the lens
    // hides, also where a longer line above goes on (magnifier.dart:188-190; flutter:
    // widgets/text_selection.dart:660-676)
    function test_hidesByTheLineOfTheFinger() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.multiline;
        const edit = field.editor;
        field.text = "a much longer first line\nshort";
        wait(0);
        const lineHeight = field.selectionHandles.lineHeight;
        const box = edit.positionToRectangle(27);
        const at = edit.mapToItem(null, box.x + 1, box.y + box.height / 2);
        const longEnd = edit.mapToItem(null, edit.positionToRectangle(24).x, 0).x;
        const shortEnd = edit.mapToItem(null, edit.positionToRectangle(30).x, 0).x;
        verify(longEnd - shortEnd > 80, longEnd - shortEnd);
        testCase.press(at.x, at.y);
        wait(700);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        verify(magnifier.visible);
        // 40 past the end of "short", within the first line
        const far = shortEnd + 40;
        testCase.moveAlong(at, Qt.point(far, at.y));
        tryCompare(magnifier, "visible", false, 1000, "past the end of the short line");
        testCase.moveAlong(Qt.point(far, at.y), Qt.point(far, at.y - lineHeight));
        tryCompare(magnifier, "visible", true, 1000, "within the long line");
        fuzzyCompare(testCase.lensOf(field).x + testCase.lensSize.width / 2, far, 0.5);
        testCase.moveAlong(Qt.point(far, at.y - lineHeight), Qt.point(far, at.y));
        tryCompare(magnifier, "visible", false, 1000, "past the end of the short line again");
        testCase.lift(far, at.y);
        compare(testCase.magnifierOf(field), null);
    }

    // In a text from right to left the ends are the line's left and right all the same
    function test_hidesPastTheLineEndsRightToLeft() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        field.LayoutMirroring.enabled = true;
        field.text = "\u05d0\u05dc\u05e4\u05d0 \u05d1\u05d8\u05d0 \u05d2\u05de\u05d0";
        wait(0);
        const first = testCase.sceneOf(field, 0).x;
        const last = testCase.sceneOf(field, field.length).x;
        verify(first - last > 40, first - last);
        const at = testCase.holdAt(field, 6);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        verify(magnifier.visible);
        // the left end, where the text ends
        testCase.moveAlong(at, Qt.point(last - 30, at.y));
        verify(magnifier.visible, "30 past the left end");
        tryVerify(() => Math.abs(testCase.lensOf(field).x + testCase.lensSize.width / 2 - last) <= 0.5);
        testCase.moveTo(last - 32, at.y);
        tryCompare(magnifier, "visible", false, 1000, "32 past the left end");
        // the right end, where it begins
        testCase.moveAlong(Qt.point(last - 32, at.y), Qt.point(first + 30, at.y));
        tryCompare(magnifier, "visible", true, 1000, "30 past the right end");
        tryVerify(() => Math.abs(testCase.lensOf(field).x + testCase.lensSize.width / 2 - first) <= 0.5);
        testCase.moveTo(first + 32, at.y);
        tryCompare(magnifier, "visible", false, 1000, "32 past the right end");
        testCase.lift(first + 32, at.y);
        compare(testCase.magnifierOf(field), null);
    }

    // The first position of the second line of a text
    function secondLineStart(edit: T.TextArea): int {
        const top = edit.positionToRectangle(0).y;
        for (let i = 1; i <= edit.length; ++i) {
            if (edit.positionToRectangle(i).y > top + 1)
                return i;
        }
        return -1;
    }

    // The ends of a line that wraps are those of the same line ended by a new line: the caret
    // at its start and the caret after its last letter, a space at the wrap included, as the
    // source asks for the end with the affinity upstream (flutter: widgets/text_selection.dart:
    // 660-676). From right to left the line with a new line is no measure, its space takes room
    // at the right: there the start is the first letter's right and the end at the last
    // letter's left, at most a space beyond it.
    function test_lineEndsOfAWrappedLine_data(): list<var> {
        return [
            {
                "tag": "a space at the wrap",
                "text": "aaaa bbbb cccc dddd"
            },
            {
                "tag": "inside a word",
                "text": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
            },
            {
                "tag": "right to left",
                "rightToLeft": true,
                "text": "\u05d0\u05d1\u05d2\u05d3 \u05d0\u05d1\u05d2\u05d3 \u05d0\u05d1\u05d2\u05d3 \u05d0\u05d1\u05d2\u05d3"
            }
        ];
    }

    function test_lineEndsOfAWrappedLine(row: var) {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.multiline;
        const edit = field.editor;
        field.width = 100;
        field.text = row.text;
        wait(50);
        const second = testCase.secondLineStart(edit);
        verify(second > 1 && second < edit.length, second);
        const wrapped = field.selectionHandles.lineEnds(second - 1);
        const below = field.selectionHandles.lineEnds(second);
        if (row.rightToLeft) {
            // the space the line wraps at is its last letter
            const right = edit.positionToRectangle(0).x;
            const left = edit.positionToRectangle(second - 1).x;
            const space = edit.positionToRectangle(second - 2).x - left;
            verify(right - left > 30, right - left);
            verify(space > 1, space);
            fuzzyCompare(wrapped.x, right, 0.01);
            verify(wrapped.y <= left + 0.01 && wrapped.y >= left - space - 0.01, wrapped.y);
            fuzzyCompare(below.x, edit.positionToRectangle(second).x, 0.01);
            fuzzyCompare(below.y, edit.positionToRectangle(edit.length).x, 0.01);
            return;
        }
        field.text = row.text.slice(0, second) + "\n" + row.text.slice(second);
        wait(50);
        compare(testCase.secondLineStart(edit), second + 1);
        const broken = field.selectionHandles.lineEnds(second - 1);
        verify(Math.abs(broken.y - broken.x) > 30, broken);
        fuzzyCompare(wrapped.x, broken.x, 0.01);
        fuzzyCompare(wrapped.y, broken.y, 0.01);
        // and the line below it, asked at its first position
        const brokenBelow = field.selectionHandles.lineEnds(second + 1);
        fuzzyCompare(below.x, brokenBelow.x, 0.01);
        fuzzyCompare(below.y, brokenBelow.y, 0.01);
    }

    // The lens shows the scene 22 below it, magnified, and not itself: under a field whose text
    // lies on red and whose top is blue, its middle is red, under the film (magnifier.dart:347)
    function test_lensPixels() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the lens is not drawn");
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        stage.red.visible = true;
        // the space between "alpha" and "beta"
        const space = testCase.sceneOf(field, 5);
        const next = testCase.sceneOf(field, 6);
        const at = Qt.point((space.x + next.x) / 2, space.y);
        testCase.press(at.x, at.y);
        wait(700);
        const magnifier = testCase.magnifierOf(field);
        verify(magnifier);
        wait(100);
        const image = grabImage(stage);
        const lens = stage.mapFromItem(null, testCase.lensOf(field));
        const pixel = Pixels.at(image, stage, lens.x + lens.width / 2, lens.y + lens.height / 2);
        // red under ARGB(8, 158, 158, 158)
        const film = 8 / 255;
        fuzzyCompare(pixel.r, 1 - film + film * 158 / 255, 0.02);
        fuzzyCompare(pixel.g, film * 158 / 255, 0.02);
        fuzzyCompare(pixel.b, film * 158 / 255, 0.02);
        testCase.lift(at.x, at.y);
    }

    name: "TextMagnifier"
    when: windowShown
    width: 400
    height: 400

    component Stage: Rectangle {
        property alias field: field
        property alias other: other
        property alias corner: corner
        property alias atRight: atRight
        property alias multiline: multiline
        property alias red: red

        width: 400
        height: 400
        color: Theme.colorScheme.surface
        Theme.brightness: Theme.Light

        TextField {
            id: corner

            width: 200
            text: testCase.words
        }

        // put near the window's right edge by its test
        TextField {
            id: atRight

            y: 80
            width: 200
            // longer than the field in every font, so that its end is at the field's right
            text: testCase.words + " " + testCase.words
        }

        Rectangle {
            id: red

            x: field.x
            y: field.y - 40
            width: field.width
            height: 40
            color: "blue"
            visible: false

            Rectangle {
                y: parent.height
                width: parent.width
                height: field.height
                color: "red"
            }
        }

        TextField {
            id: field

            x: 40
            y: 150
            width: 300
            text: testCase.words
            border: TextField.Outline
        }

        TextField {
            id: other

            x: 40
            y: 220
            width: 300
        }

        MultilineTextField {
            id: multiline

            x: 40
            y: 290
            width: 300
            maxLines: 2
            text: "line one\nline two\nline three\nline four"
        }
    }

    Component {
        id: bareComponent

        TextMagnifier {}
    }

    Component {
        id: fieldComponent

        TextField {
            x: 40
            y: 150
            width: 300
            text: testCase.words
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
