// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's handles of a selection (TextSelectionHandles.qml): with Theme.StyleControls on
// Android, Fuchsia and iOS, for a finger or a stylus. A tap shows the collapsed handle under the
// cursor, a double tap and a long press select a word and show two; a handle is dragged; typing
// and the loss of the focus take them away. The places are the source's: the anchor of each
// handle (text_selection.dart:110-118) at the bottom of the line where the selection ends
// (flutter: rendering/editable.dart:1745-1757).
TestCase {
    id: testCase

    readonly property string words: "alpha beta gamma delta"
    readonly property string word: "alphabetagammadelta"

    function init() {
        // a tap of the test before is no first tap of a double one
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    property bool activationLost: false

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

    // The place of a position of a field, at the bottom of its line, in the field
    function bottomOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return Qt.point(input.x + field.positionToRectangle(position).x, input.y + input.height);
    }

    // Where a position is in the middle of its line, to press there
    function middleOf(field: TextField, position: int): point {
        const input = field.inputItem;
        return Qt.point(input.x + field.positionToRectangle(position).x + 1, input.y + input.height / 2);
    }

    function tap(item: Item, x: real, y: real) {
        const touch = touchEvent(item);
        touch.press(0, item, x, y).commit();
        touch.release(0, item, x, y).commit();
        testCase.skipIfActivationLost();
        // Qt's release and what follows it
        wait(0);
    }

    function doubleTap(item: Item, x: real, y: real) {
        testCase.tap(item, x, y);
        wait(50);
        testCase.tap(item, x, y);
    }

    function longPress(item: Item, x: real, y: real) {
        const touch = touchEvent(item);
        touch.press(0, item, x, y).commit();
        wait(700);
        touch.release(0, item, x, y).commit();
        testCase.skipIfActivationLost();
        wait(0);
    }

    // The drawn handle's corner, not turned, in an item
    function cornerOf(handle: Item, item: Item): point {
        return handle.mapToItem(item, 0, 0);
    }

    function samePlace(a: point, b: point): bool {
        return Math.abs(a.x - b.x) < 0.01 && Math.abs(a.y - b.y) < 0.01;
    }

    // The middle of a handle, where the finger takes it, in the scene
    function handleCenter(handle: Item): point {
        return handle.mapToItem(null, handle.width / 2, handle.height / 2);
    }

    // Drags a handle with a finger from its middle, in steps, until the finger is at a place of
    // an item. The source takes the finger's x as the place in the text (text_selection.dart:
    // 805-808), and the line from where the finger was on the handle.
    function dragHandle(handle: Item, item: Item, x: real, y: real) {
        const window = handle.Window.window;
        verify(window);
        const start = testCase.handleCenter(handle);
        const end = item.mapToItem(null, x, y);
        const dx = end.x - start.x;
        const dy = end.y - start.y;
        const root = window.contentItem;
        const touch = touchEvent(root);
        touch.press(0, root, start.x, start.y).commit();
        for (let i = 1; i <= 10; ++i) {
            touch.move(0, root, start.x + dx * i / 10, start.y + dy * i / 10).commit();
            wait(10);
        }
        touch.release(0, root, start.x + dx, start.y + dy).commit();
        testCase.skipIfActivationLost();
        wait(0);
    }

    // With the platform's controls nothing changes: no handles for any gesture
    function test_platformControlsHaveNoHandles() {
        const stage = createStage(Theme.Android, Theme.PlatformControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        verify(field.activeFocus);
        compare(field.startHandleItem, null);
        wait(600);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.startHandleItem, null);
        compare(field.endHandleItem, null);
        wait(600);
        testCase.longPress(field, place.x, place.y);
        compare(field.startHandleItem, null);
        compare(field.endHandleItem, null);
    }

    function test_tapShowsTheCollapsedHandle() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        verify(field.activeFocus);
        compare(field.cursorPosition, 8);
        verify(field.startHandleItem);
        compare(field.endHandleItem, null);
        const handle = field.startHandleItem;
        compare(handle.width, 22);
        compare(handle.height, 22);
        // anchor (11, -4) at the bottom of the line under the cursor
        const bottom = testCase.bottomOf(field, 8);
        const corner = testCase.cornerOf(handle, field);
        verify(testCase.samePlace(corner, Qt.point(bottom.x - 11, bottom.y + 4)), corner + " " + bottom);
        // it fades in
        tryCompare(handle, "opacity", 1, 1000);
    }

    // An empty field shows no handle after a tap (text_field.dart:1440-1444)
    function test_tapInAnEmptyField() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        field.text = "";
        testCase.tap(field, 100, field.height / 2);
        verify(field.activeFocus);
        compare(field.startHandleItem, null);
    }

    function test_doubleTapSelectsAWord_data(): list<var> {
        return [
            {
                "tag": "android",
                "platform": Theme.Android
            },
            {
                "tag": "fuchsia",
                "platform": Theme.Fuchsia
            }
        ];
    }

    // iOS has cupertino_ui's handles: tst_cupertinoselection.qml
    function test_doubleTapSelectsAWord(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.selectedText, "beta");
        verify(field.startHandleItem);
        verify(field.endHandleItem);
        // the left handle has its anchor at its top right corner, the right one at its top left
        const start = testCase.bottomOf(field, 6);
        const end = testCase.bottomOf(field, 10);
        const startCorner = testCase.cornerOf(field.startHandleItem, field);
        const endCorner = testCase.cornerOf(field.endHandleItem, field);
        verify(testCase.samePlace(startCorner, Qt.point(start.x - 22, start.y)), startCorner + " " + start);
        verify(testCase.samePlace(endCorner, end), endCorner + " " + end);
    }

    function test_longPressSelectsAWord() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 13);
        testCase.longPress(field, place.x, place.y);
        verify(field.activeFocus);
        compare(field.selectedText, "gamma");
        verify(field.startHandleItem);
        verify(field.endHandleItem);
        // it stays after another long press, which selects that word
        const other = testCase.middleOf(field, 2);
        testCase.longPress(field, other.x, other.y);
        compare(field.selectedText, "alpha");
        verify(field.endHandleItem);
    }

    // The source's iOS tap: the cursor at the edge of the word nearer the end, and a tap in a
    // selection of a field with the focus keeps it (text_selection.dart:2649-2722)
    function test_iosTap() {
        const stage = createStage(Theme.IOS, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        compare(field.cursorPosition, 10);
        verify(field.startHandleItem);
        // cupertino_ui's collapsed handle: drawn as nothing, its box centered on the line
        // (text_selection.dart:147-150, :173-178), with the knob of iOS, 16.7 across (native,
        // measured on iOS against UITextView)
        const bottom = testCase.bottomOf(field, 10);
        const lineHeight = field.selectionHandles.lineHeight;
        const knob = 16.7;
        verify(testCase.samePlace(testCase.cornerOf(field.startHandleItem, field), Qt.point(bottom.x - knob / 2, bottom.y - lineHeight - (knob - 1.5) / 2)));
        wait(600);
        field.select(6, 16);
        testCase.tap(field, place.x, place.y);
        compare(field.selectionStart, 6);
        compare(field.selectionEnd, 16);
    }

    // On iOS a long press in a field with the focus puts the cursor there (text_selection.dart:
    // 2758-2780)
    function test_iosLongPressInAFocusedField() {
        const stage = createStage(Theme.IOS, Theme.StyleControls);
        const field = stage.field;
        field.forceActiveFocus();
        const place = testCase.middleOf(field, 8);
        testCase.longPress(field, place.x, place.y);
        compare(field.selectedText, "");
        compare(field.cursorPosition, 8);
        verify(field.startHandleItem);
        compare(field.endHandleItem, null);
    }

    // On iOS a long press in a field without the focus selects the word (text_selection.dart:
    // 2754-2757)
    function test_iosLongPressInAFieldWithoutFocus() {
        const stage = createStage(Theme.IOS, Theme.StyleControls);
        const field = stage.field;
        verify(!field.activeFocus);
        const place = testCase.middleOf(field, 8);
        testCase.longPress(field, place.x, place.y);
        verify(field.activeFocus);
        // the cursor's way, as UITextField's (decision 0024): no word, the collapsed handle
        compare(field.selectedText, "");
        verify(field.startHandleItem);
        compare(field.endHandleItem, null);
        // a field that can only be read: the word
        field.readOnly = true;
        field.focus = false;
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.longPress(field, place.x, place.y);
        verify(field.activeFocus);
        compare(field.selectedText, "beta");
        verify(field.startHandleItem);
        verify(field.endHandleItem);
    }

    function test_dragTheEndHandle() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.selectedText, "beta");
        const handle = field.endHandleItem;
        testCase.dragHandle(handle, field, testCase.middleOf(field, 16).x, testCase.handleCenter(handle).y - field.mapToItem(null, 0, 0).y);
        compare(field.selectionStart, 6);
        compare(field.selectionEnd, 16);
        verify(field.endHandleItem);
        const end = testCase.bottomOf(field, 16);
        verify(testCase.samePlace(testCase.cornerOf(field.endHandleItem, field), end));
    }

    // Past the other end: Android stops before it, iOS turns the selection round
    // (text_selection.dart:845-847, :806-829)
    function test_dragPastTheOtherEnd_data(): list<var> {
        return [
            {
                "tag": "android",
                "platform": Theme.Android,
                "start": 6,
                "crosses": false
            },
            {
                "tag": "ios",
                "platform": Theme.IOS,
                "start": 2,
                "crosses": true
            }
        ];
    }

    function test_dragPastTheOtherEnd(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.selectedText, "beta");
        const handle = field.endHandleItem;
        testCase.dragHandle(handle, field, testCase.middleOf(field, 2).x, testCase.handleCenter(handle).y - field.mapToItem(null, 0, 0).y);
        compare(field.selectionStart, row.start);
        if (row.crosses)
            compare(field.selectionEnd, 6);
        else
            verify(field.selectionEnd > 6, "ends at " + field.selectionEnd);
    }

    function test_dragTheCollapsedHandle() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        const handle = field.startHandleItem;
        // further than kPanSlop
        testCase.dragHandle(handle, field, testCase.middleOf(field, 16).x, testCase.handleCenter(handle).y - field.mapToItem(null, 0, 0).y);
        compare(field.cursorPosition, 16);
        compare(field.selectedText, "");
        verify(field.startHandleItem);
    }

    // A short drag that begins on the drawn handle moves it: there the handle's tap and its pan
    // are alone, the tap gives up at kTouchSlop and the pan wins as the last one
    // (flutter: gestures/recognizer.dart:651-652, :726-727; gestures/arena.dart:251-255;
    // gestures/monodrag.dart:738-745); iOS's collapsed handle takes the drag at once
    // (widgets/text_selection.dart:2103-2108, :2136-2138; gestures/gesture_settings.dart:41)
    function test_shortDragFromTheDrawnHandle_data(): list<var> {
        return [
            {
                "tag": "android end",
                "platform": Theme.Android,
                "collapsed": false,
                "distance": 30
            },
            {
                "tag": "ios end",
                "platform": Theme.IOS,
                "collapsed": false,
                "distance": 30
            },
            {
                "tag": "ios collapsed",
                "platform": Theme.IOS,
                "collapsed": true,
                "distance": 10
            }
        ];
    }

    function test_shortDragFromTheDrawnHandle(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        if (row.collapsed)
            testCase.tap(field, place.x, place.y);
        else
            testCase.doubleTap(field, place.x, place.y);
        const start = field.selectionStart;
        const end = field.selectionEnd;
        const handle = row.collapsed ? field.startHandleItem : field.endHandleItem;
        verify(handle);
        const from = field.mapFromItem(null, testCase.handleCenter(handle));
        const to = Qt.point(from.x - row.distance, from.y);
        // where the finger is let go: the touch of a test goes to whole points of the scene
        // (Qt 6.11.3, quicktestevent.cpp, QQuickTouchEventSequence), and the font decides
        // whether that is on the other side of the middle of a letter
        const scene = field.mapToItem(null, to.x, to.y);
        const landed = field.mapFromItem(null, Math.round(scene.x), Math.round(scene.y));
        const input = field.inputItem;
        const expected = field.positionAt(landed.x, input.y + input.height / 2);
        verify(expected < end, "the drag goes back " + (end - expected));
        testCase.dragHandle(handle, field, to.x, to.y);
        compare(field.selectionStart, row.collapsed ? expected : start);
        compare(field.selectionEnd, expected);
    }

    // The square that takes the finger reaches into the line above the handle; a tap there,
    // beside the drawn handle, is the text's: the source's square takes a drag only and lets
    // the rest through (flutter: widgets/text_selection.dart:2122-2143)
    function test_tapBesideTheHandle() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        compare(field.cursorPosition, 8);
        const handle = field.startHandleItem;
        const square = handle.parent;
        // in the line of the text, in the square, and not on the drawn handle
        const bottom = testCase.bottomOf(field, 10);
        const x = bottom.x + 1;
        const y = bottom.y - 3;
        verify(square.contains(square.mapFromItem(field, x, y)));
        verify(!handle.contains(handle.mapFromItem(field, x, y)));
        // no double tap
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.tap(field, x, y);
        compare(field.cursorPosition, 10);
        verify(field.startHandleItem);
    }

    function test_typingHides() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        verify(field.startHandleItem);
        keyClick(Qt.Key_X);
        compare(field.text, "alpha bexta gamma delta");
        compare(field.startHandleItem, null);
    }

    function test_focusLossHides() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        verify(field.endHandleItem);
        stage.other.forceActiveFocus();
        compare(field.startHandleItem, null);
        compare(field.endHandleItem, null);
    }

    function test_disabledHides() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        verify(field.endHandleItem);
        field.enabled = false;
        compare(field.endHandleItem, null);
    }

    // The platform's controls again: the style's handles go at once
    // The gestures on the three controls that a text is typed into, on every kind of platform
    function gestures(): list<var> {
        const rows = [];
        const platforms = [["android", Theme.Android], ["ios", Theme.IOS], ["macos", Theme.MacOS], ["windows", Theme.Windows]];
        for (const control of ["TextField", "MultilineTextField", "SearchBar"]) {
            for (const [name, platform] of platforms) {
                for (const gesture of ["long press", "double tap", "double click", "secondary click"])
                    rows.push({
                        "tag": `${control}, ${name}, ${gesture}`,
                        "control": control,
                        "platform": platform,
                        "gesture": gesture
                    });
            }
        }
        return rows;
    }

    // The control of a row, with a text of one word, so that a press anywhere in it is in the word
    function createControl(row: var): Item {
        const stage = createStage(row.platform, Theme.StyleControls);
        const component = row.control === "TextField" ? fieldComponent : row.control === "SearchBar" ? barComponent : multilineComponent;
        const control = createTemporaryObject(component, stage) as Item;
        verify(control);
        waitForRendering(control);
        return control;
    }

    function selectedIn(control: Item): string {
        return (control as MultilineTextField)?.editor.selectedText ?? (control as T.TextField).selectedText;
    }

    function handlesOf(control: Item): TextSelectionHandles {
        return (control as MultilineTextField)?.selectionHandles ?? (control as TextField)?.selectionHandles ?? (control as SearchBar).selectionHandles;
    }

    function perform(control: Item, gesture: string) {
        const input = (control as MultilineTextField)?.inputItem ?? (control as TextField)?.inputItem ?? (control as SearchBar).inputItem;
        const place = input.mapToItem(control, 40, 12);
        if (gesture === "long press") {
            testCase.longPress(control, place.x, place.y);
        } else if (gesture === "double tap") {
            testCase.doubleTap(control, place.x, place.y);
        } else if (gesture === "double click") {
            mouseDoubleClickSequence(control, place.x, place.y);
        } else {
            mouseClick(control, place.x, place.y, Qt.RightButton);
        }
        testCase.skipIfActivationLost();
        wait(0);
    }

    // Text that is not to be selected, the source's enableInteractiveSelection: false
    // (widgets/text_selection.dart:2462, 2749, 2896, 2954): no gesture selects, shows a handle or the
    // toolbar, or takes the focus. Qt gives a field the focus by itself when it is pressed, unless its
    // activeFocusOnPress is false; the bar takes it with every tap (search_anchor.dart:1912-1917).
    function test_noSelection_data(): list<var> {
        return testCase.gestures();
    }

    function test_noSelection(row: var) {
        const control = createControl(row);
        const editor = (control as MultilineTextField)?.editor ?? control;
        editor["selectByMouse"] = false;
        editor["activeFocusOnPress"] = false;
        testCase.perform(control, row.gesture);
        compare(testCase.selectedIn(control), "");
        const handles = testCase.handlesOf(control);
        compare(handles.startHandleItem, null);
        compare(handles.endHandleItem, null);
        compare(handles.toolbarShowing, false);
        if (row.control !== "SearchBar" || row.gesture === "secondary click")
            compare(control.activeFocus, false);
    }

    // selectByMouse is true where an app says nothing (Qt 6.11: TextInput and TextEdit,
    // selectByMouse), and every gesture does what it does
    function test_selectionByDefault_data(): list<var> {
        return testCase.gestures();
    }

    function test_selectionByDefault(row: var) {
        const control = createControl(row);
        const editor = (control as MultilineTextField)?.editor ?? control;
        compare(editor["selectByMouse"], true);
        testCase.perform(control, row.gesture);
        compare(control.activeFocus, true);
        const cupertino = row.platform === Theme.IOS || row.platform === Theme.MacOS;
        if (row.gesture === "double tap" || row.gesture === "double click")
            compare(testCase.selectedIn(control), testCase.word);
        else if (row.gesture === "secondary click" && !cupertino)
            compare(testCase.selectedIn(control), "");
        else if (row.gesture === "secondary click" && row.control !== "MultilineTextField")
            // a TextArea has the focus from the press on, by Qt, and what is selected then goes by
            // where its cursor was
            compare(testCase.selectedIn(control), testCase.word);
        else if (row.gesture === "long press" && !cupertino)
            compare(testCase.selectedIn(control), testCase.word);
        else if (row.gesture === "long press" && row.platform === Theme.IOS)
            // the cursor's way (decision 0024)
            compare(testCase.selectedIn(control), "");
        if (row.gesture === "secondary click")
            verify(testCase.handlesOf(control).toolbarShowing);
    }

    function test_switchToThePlatformsControls() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        verify(field.endHandleItem);
        stage.Theme.selectionControls = Theme.PlatformControls;
        compare(field.startHandleItem, null);
        compare(field.endHandleItem, null);
    }

    // A mouse and a platform without handles show none
    function test_noHandles_data(): list<var> {
        return [
            {
                "tag": "mouse",
                "platform": Theme.Android,
                "mouse": true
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
                "tag": "windows",
                "platform": Theme.Windows,
                "mouse": false
            }
        ];
    }

    function test_noHandles(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        if (row.mouse) {
            mouseClick(field, place.x, place.y);
            compare(field.startHandleItem, null);
            mouseDoubleClickSequence(field, place.x, place.y);
            compare(field.selectedText, "beta");
        } else {
            testCase.tap(field, place.x, place.y);
            compare(field.startHandleItem, null);
            wait(600);
            // a double tap selects the word there too (text_selection.dart:2953-2960), and the
            // platform's controls draw no handles (desktopTextSelectionHandleControls)
            testCase.doubleTap(field, place.x, place.y);
            compare(field.selectedText, "beta");
        }
        compare(field.startHandleItem, null);
        compare(field.endHandleItem, null);
    }

    // In a layout from right to left the start's handle is the right one (text_selection.dart:
    // 552-565), its anchor at its top left corner
    function test_rightToLeft() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        field.LayoutMirroring.enabled = true;
        field.text = "אלפא בטא גמא";
        wait(0);
        const middle = field.positionToRectangle(6);
        const input = field.inputItem;
        testCase.doubleTap(field, input.x + middle.x + 1, input.y + input.height / 2);
        compare(field.selectedText, "בטא");
        const start = testCase.bottomOf(field, 5);
        const end = testCase.bottomOf(field, 8);
        verify(start.x > end.x);
        verify(testCase.samePlace(testCase.cornerOf(field.startHandleItem, field), start));
        verify(testCase.samePlace(testCase.cornerOf(field.endHandleItem, field), Qt.point(end.x - 22, end.y)));
    }

    // The color is the theme's primary, and the drawn handle is 22 wide
    function test_color() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        const handle = field.startHandleItem;
        tryCompare(handle, "opacity", 1, 1000);
        // the window's picture: the overlay is above the stage
        const image = grabImage(stage);
        const middle = handle.mapToItem(stage, 11, 11);
        const pixel = Pixels.at(image, stage, middle.x, middle.y);
        verify(Qt.colorEqual(pixel, field.Theme.colorScheme.primary), pixel + " " + field.Theme.colorScheme.primary);
    }

    // The handles stay whole outside a clipping ancestor: they are in the overlay
    function test_notCutOff() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.tap(field, place.x, place.y);
        const handle = field.startHandleItem;
        verify(handle);
        for (let item = handle; item; item = item.parent)
            verify(item !== stage.clipper);
    }

    function test_selectableText() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const text = stage.readable;
        const place = text.positionToRectangle(8);
        testCase.tap(text, place.x + 1, place.y + place.height / 2);
        compare(text.startHandleItem, null);
        wait(600);
        testCase.doubleTap(text, place.x + 1, place.y + place.height / 2);
        compare(text.selectedText, "beta");
        verify(text.startHandleItem);
        verify(text.endHandleItem);
        // a tap away from the handles ends the selection and its handles
        wait(600);
        const away = text.positionToRectangle(19);
        testCase.tap(text, away.x + 1, away.y + away.height / 2);
        compare(text.selectedText, "");
        compare(text.startHandleItem, null);
        compare(text.endHandleItem, null);
    }

    // The handles' places are not asked for before a handle shows: a TextEdit that is asked for
    // a place before it is complete drops the text it was declared with, and an anchor moves it
    // while it is made
    function test_selectableTextKeepsItsText() {
        const text = createTemporaryQmlObject("import Material3; SelectableText { anchors.centerIn: parent; width: 240; text: \"one\\ntwo\" }", testCase) as SelectableText;
        verify(text);
        compare(text.text, "one\ntwo");
        compare(text.lineCount, 2);
    }

    // An end that is scrolled out of the field's text fades out, and in again
    function test_multilineScroll() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.multiline;
        const edit = field.editor;
        const place = edit.positionToRectangle(2);
        testCase.doubleTap(edit, place.x + 1, place.y + place.height / 2);
        compare(edit.selectedText, "line");
        const handle = field.endHandleItem;
        verify(handle);
        tryCompare(handle, "opacity", 1, 1000);
        // at the end of the word, at the bottom of the selection's box, which reaches a little
        // into the next line (BoxHeightStyle.includeLineSpacingMiddle)
        const corner = handle.mapToItem(field, 0, 0);
        fuzzyCompare(corner.x, edit.mapToItem(field, edit.positionToRectangle(4).x, 0).x, 0.01);
        const lineBottom = field.flickable.mapToItem(field, 0, 24).y;
        verify(corner.y > lineBottom && corner.y < lineBottom + 6, corner.y + " " + lineBottom);
        field.flickable.contentY = 48;
        tryCompare(handle, "opacity", 0, 1000);
        field.flickable.contentY = 0;
        tryCompare(handle, "opacity", 1, 1000);
    }

    // In an open modal popup the handles are in the popup's item, where the overlay lets their
    // presses through (TextSelectionHandles.qml)
    function test_inAPopup() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const popup = stage.popup;
        popup.open();
        tryCompare(popup, "opened", true);
        const field = stage.popupField;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.selectedText, "beta");
        const handle = field.endHandleItem;
        verify(handle);
        let inPopup = false;
        for (let item = handle; item; item = item.parent)
            inPopup = inPopup || item === popup.contentItem.parent;
        verify(inPopup);
        testCase.dragHandle(handle, field, testCase.middleOf(field, 16).x, testCase.handleCenter(handle).y - field.mapToItem(null, 0, 0).y);
        compare(field.selectionEnd, 16);
        verify(popup.opened);
    }

    name: "TextSelectionHandles"
    when: windowShown
    width: 400
    height: 400

    component Stage: Rectangle {
        property alias field: field
        property alias other: other
        property alias readable: readable
        property alias multiline: multiline
        property alias clipper: clipper
        property alias popup: popup
        property alias popupField: popupField

        width: 400
        height: 400
        color: Theme.colorScheme.surface
        Theme.brightness: Theme.Light

        Item {
            id: clipper

            x: 20
            y: 10
            width: 300
            height: 60
            clip: true

            TextField {
                id: field

                width: 300
                text: testCase.words
            }
        }

        TextField {
            id: other

            x: 20
            y: 80
            width: 300
        }

        SelectableText {
            id: readable

            x: 20
            y: 150
            width: 300
            text: testCase.words
        }

        MultilineTextField {
            id: multiline

            x: 20
            y: 220
            width: 300
            maxLines: 2
            text: "line one\nline two\nline three\nline four"
        }

        T.Popup {
            id: popup

            x: 20
            y: 20
            width: 340
            height: 120
            modal: true
            popupType: T.Popup.Item

            TextField {
                id: popupField

                x: 10
                y: 10
                width: 300
                text: testCase.words
            }
        }
    }

    Component {
        id: fieldComponent

        TextField {
            x: 20
            y: 300
            width: 300
            text: testCase.word
        }
    }

    Component {
        id: multilineComponent

        MultilineTextField {
            x: 20
            y: 300
            width: 300
            text: testCase.word
        }
    }

    Component {
        id: barComponent

        SearchBar {
            x: 20
            y: 300
            width: 300
            text: testCase.word
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
