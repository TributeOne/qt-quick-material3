// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's magnifier of a selection (TextMagnifier.qml) and the long press that goes on into a
// drag (TextSelectionHandles.qml): with Theme.StyleControls on Android and iOS, for a finger. The
// magnifier shows while a handle is dragged and while a long press is held (flutter:
// widgets/text_selection.dart:747-753, :2237-2247, :2792, :2859); where it stands is material_ui's
// TextMagnifier (magnifier.dart:122-220), its look material_ui's Magnifier (magnifier.dart:
// 253-364). A long press that moves selects word by word, or on iOS in a field with the focus moves
// the cursor (flutter: widgets/text_selection.dart:2808-2860).
TestCase {
    id: testCase

    readonly property string words: "alpha beta gamma delta"
    // magnifier.dart:277, :284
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
        return (field as TextField)?.selectionHandles.magnifier ?? (field as MultilineTextField)?.selectionHandles.magnifier ?? null;
    }

    // The lens in the scene
    function lensOf(field: Item): rect {
        const magnifier = testCase.magnifierOf(field);
        const corner = magnifier.lensItem.mapToItem(null, 0, 0);
        return Qt.rect(corner.x, corner.y, magnifier.lensItem.width, magnifier.lensItem.height);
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
    // focal point; inside the window (magnifier.dart:122-196)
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
    // (magnifier.dart:160-180)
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
            },
            {
                "tag": "ios",
                "platform": Theme.IOS
            }
        ];
    }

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
        testCase.expectAt(field, start.x - 30, field.selectionEnd);
        testCase.lift(start.x - 30, start.y);
        compare(testCase.magnifierOf(field), null);
    }

    // Fuchsia has the handles and no magnifier (magnifier.dart:52-56, flutter:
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

    // On iOS a long press in a field with the focus moves the cursor, and without the focus it
    // selects words (text_selection.dart:2822-2846)
    function test_iosLongPressDrag() {
        const stage = createStage(Theme.IOS, Theme.StyleControls);
        const field = stage.field;
        field.forceActiveFocus();
        let at = testCase.holdAt(field, 8);
        compare(field.cursorPosition, 8);
        verify(testCase.magnifierOf(field));
        const gamma = testCase.sceneOf(field, 13);
        testCase.moveAlong(at, Qt.point(gamma.x + 1, at.y));
        compare(field.selectedText, "");
        compare(field.cursorPosition, 13);
        testCase.lift(gamma.x + 1, at.y);
        compare(field.cursorPosition, 13);
        compare(testCase.magnifierOf(field), null);
        stage.other.forceActiveFocus();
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

    // On iOS a long press in a field with the focus floats a cursor with the finger, the line's
    // height and 2 more, the caret's width, grown by 0.5 to the sides and 1 above and below,
    // half of a line above the finger and kept within the text by 4 and 5, in the cursor's color
    // at 0.75 with round corners of 1; the cursor itself is not drawn where it is less than 15
    // away. At the release it goes to the cursor's place in 125 ms, shrinking, and the cursor
    // shows again (flutter: widgets/editable_text.dart:2619, :3795-3908;
    // rendering/editable.dart:28-43, :2321-2325, :2463-2564, :3027-3088)
    function test_floatingCursor() {
        const stage = createStage(Theme.IOS, Theme.StyleControls);
        const field = stage.field;
        field.forceActiveFocus();
        const input = field.inputItem;
        const lineHeight = input.height;
        const at = testCase.holdAt(field, 8);
        const item = field.selectionHandles.floatingCursorItem as Rectangle;
        verify(item);
        compare(item.radius, 1);
        const color = field.cursorColor;
        verify(Qt.colorEqual(item.color, Qt.rgba(color.r, color.g, color.b, color.a * 0.75)), item.color);
        let finger = input.mapFromItem(null, at.x, at.y);
        let floating = testCase.floatingOf(field);
        fuzzyCompare(floating.width, 2 + 1, 0.001);
        fuzzyCompare(floating.height, lineHeight + 2 + 2, 0.001);
        // the touch of a test lands on a whole pixel
        fuzzyCompare(floating.x, finger.x - 0.5, 0.5);
        fuzzyCompare(floating.y, Math.max(-4, Math.min(finger.y - lineHeight / 2, 5)) - 1, 0.01);
        verify(!testCase.caretOf(field).visible, "the cursor under it is not drawn");
        // it follows the finger, also below the line as far as 5
        const gamma = testCase.sceneOf(field, 13);
        testCase.moveAlong(at, Qt.point(gamma.x + 1, at.y + 20));
        finger = input.mapFromItem(null, gamma.x + 1, at.y + 20);
        floating = testCase.floatingOf(field);
        // the touch of a test lands on a whole pixel
        fuzzyCompare(floating.x, finger.x - 0.5, 0.5);
        fuzzyCompare(floating.y, 5 - 1, 0.01);
        compare(field.cursorPosition, 13);
        testCase.lift(gamma.x + 1, at.y + 20);
        // on its way to the cursor, and gone after it
        verify(field.selectionHandles.floatingCursorItem);
        tryCompare(field.selectionHandles, "floatingCursorItem", null, 1000);
        compare(field.cursorPosition, 13);
        const caret = testCase.caretOf(field);
        verify(caret.visible);
        verify(Qt.colorEqual(caret.color, color), caret.color);
    }

    // Only there: not on Android, not without the focus
    function test_noFloatingCursor() {
        let stage = createStage(Theme.Android, Theme.StyleControls);
        stage.field.forceActiveFocus();
        let at = testCase.holdAt(stage.field, 8);
        compare(stage.field.selectionHandles.floatingCursorItem, null);
        testCase.lift(at.x, at.y);
        stage = createStage(Theme.IOS, Theme.StyleControls);
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        at = testCase.holdAt(stage.field, 8);
        compare(stage.field.selectedText, "beta");
        compare(stage.field.selectionHandles.floatingCursorItem, null);
        testCase.lift(at.x, at.y);
    }

    // It stays in the window: at its top and left edges the lens is pushed in, and the point it
    // magnifies stays at the line's middle and at least half of what it shows inside the field
    // (magnifier.dart:149-196)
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
        // what the lens shows inside the field's right (magnifier.dart:152-186)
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
    // 63, :198-238). The long press keeps the finger: the field's Flickable does not scroll.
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

    // The lens shows the scene 22 below it, magnified, and not itself: under a field whose text
    // lies on red and whose top is blue, its middle is red, under the film (magnifier.dart:259)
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
        id: stageComponent

        Stage {}
    }
}
