// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The style's toolbar of a selection and the pointer's menu (TextSelectionHandles.qml,
// TextSelectionToolbar.qml, DesktopTextSelectionToolbar.qml): with Theme.StyleControls the
// toolbar on Android and iOS, the pointer's menu on Fuchsia, Linux, macOS and Windows, for a
// finger and a secondary click. When they show, which buttons they have, what the buttons do and where they stand
// are the framework's (editable_text.dart, text_selection.dart) and material_ui's
// (text_selection_toolbar.dart, desktop_text_selection_toolbar.dart).
TestCase {
    id: testCase

    readonly property string words: "alpha beta gamma delta"

    property bool activationLost: false

    function init() {
        // a tap of the test before is no first tap of a double one
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    // A test that writes the clipboard runs only offscreen, where the clipboard is the process's
    // own (Qt 6.11.3: the offscreen platform keeps the default QPlatformClipboard). In a window
    // it is the system's, the user's.
    function skipUnlessOwnClipboard() {
        if (Qt.platform.pluginName !== "offscreen")
            skip("Writes the clipboard, which is the user's in a window; runs only offscreen.");
    }

    // Every stage puts a text on the clipboard
    function createStage(platform: int, controls: int): Stage {
        testCase.skipUnlessOwnClipboard();
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.selectionControls = controls;
        // text on the clipboard
        stage.source.selectAll();
        stage.source.copy();
        return stage;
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

    // A long press on a word of a field, which shows the toolbar at its end
    function selectWord(field: TextField, position: int) {
        const place = testCase.middleOf(field, position);
        testCase.longPress(field, place.x, place.y);
    }

    function toolbarOf(handles: TextSelectionHandles): TextSelectionToolbar {
        return handles.toolbar as TextSelectionToolbar;
    }

    function menuOf(handles: TextSelectionHandles): DesktopTextSelectionToolbar {
        return handles.toolbar as DesktopTextSelectionToolbar;
    }

    // cupertino_ui's toolbar, on iOS (tst_cupertinoselection.qml)
    function cupertinoOf(handles: TextSelectionHandles): CupertinoTextSelectionToolbar {
        return handles.toolbar as CupertinoTextSelectionToolbar;
    }

    // The texts of the buttons that show, in their order
    function shownLabels(handles: TextSelectionHandles): string {
        const toolbar = testCase.toolbarOf(handles);
        const menu = testCase.menuOf(handles);
        const cupertino = testCase.cupertinoOf(handles);
        const shown = [];
        for (let i = 0; i < handles.labels.length; ++i) {
            const button = toolbar ? toolbar.buttonAt(i) : menu ? menu.buttonAt(i) : cupertino ? cupertino.buttonAt(i) : null;
            if (button)
                shown.push(button.text);
        }
        return shown.join(", ");
    }

    // A tap of a finger on the button of a label
    function press(handles: TextSelectionHandles, label: string) {
        const toolbar = testCase.toolbarOf(handles);
        verify(toolbar, "no toolbar");
        const index = handles.labels.indexOf(label);
        const button = toolbar.buttonAt(index);
        verify(button, label + " is not shown");
        testCase.tap(button, button.width / 2, button.height / 2);
    }

    function click(handles: TextSelectionHandles, label: string) {
        const menu = testCase.menuOf(handles);
        verify(menu, "no menu");
        const button = menu.buttonAt(handles.labels.indexOf(label));
        verify(button, label + " is not shown");
        mouseClick(button, button.width / 2, button.height / 2);
        wait(0);
    }

    // The selection's top and bottom, in the overlay
    function selectionTopIn(field: TextField, overlay: Item): real {
        return field.selectionItem.mapToItem(overlay, 0, 0).y;
    }

    // With the platform's controls nothing changes: no toolbar for a finger, no menu for a
    // secondary click
    function test_platformControlsShowNone_data(): list<var> {
        return [
            {
                "tag": "android",
                "platform": Theme.Android
            },
            {
                "tag": "linux",
                "platform": Theme.Linux
            }
        ];
    }

    function test_platformControlsShowNone(row: var) {
        const stage = createStage(row.platform, Theme.PlatformControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.longPress(field, place.x, place.y);
        compare(field.selectionHandles.toolbar, null);
        wait(600);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.selectionHandles.toolbar, null);
        field.forceActiveFocus();
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        compare(field.selectionHandles.toolbar, null);
    }

    // The buttons by the framework's rules for the platform (editable_text.dart:2147-2197,
    // :2649-2734): Share only where the app takes it, on Android before Select all, on iOS
    // after it; Select all on iOS only for a cursor
    function test_buttons_data(): list<var> {
        return [
            {
                "tag": "android",
                "platform": Theme.Android,
                "share": false,
                "labels": "Cut, Copy, Paste, Select all"
            },
            {
                "tag": "android, share",
                "platform": Theme.Android,
                "share": true,
                "labels": "Cut, Copy, Paste, Share, Select all"
            },
            {
                "tag": "fuchsia, share",
                "platform": Theme.Fuchsia,
                "share": true,
                "labels": "Cut, Copy, Paste, Select all"
            },
            {
                "tag": "ios, share",
                "platform": Theme.IOS,
                "share": true,
                "labels": "Cut, Copy, Paste, Share..."
            }
        ];
    }

    function test_buttons(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        stage.Theme.selectionShare = row.share;
        const field = stage.field;
        // on iOS a long press in this field selects no word (decision 0024): a double tap
        if (row.platform === Theme.IOS) {
            const place = testCase.middleOf(field, 8);
            testCase.doubleTap(field, place.x, place.y);
        } else {
            testCase.selectWord(field, 8);
        }
        compare(field.selectedText, "beta");
        verify(field.selectionHandles.toolbar);
        compare(testCase.shownLabels(field.selectionHandles), row.labels);
    }

    // A text that can only be read has no Cut and no Paste
    function test_readOnly() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        field.readOnly = true;
        testCase.selectWord(field, 8);
        compare(field.selectedText, "beta");
        compare(testCase.shownLabels(field.selectionHandles), "Copy, Select all");
    }

    // A password has neither Cut nor Copy (editable_text.dart:2667-2682)
    function test_password() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        field.echoMode = TextInput.Password;
        field.forceActiveFocus();
        field.select(6, 10);
        field.selectionHandles.showToolbar(true, false);
        compare(testCase.shownLabels(field.selectionHandles), "Paste, Select all");
    }

    // A tap on the cursor's handle turns the toolbar on, another one off with the handle
    // (text_field.dart:1493-1497)
    function test_collapsedHandleToggles() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 10);
        testCase.tap(field, place.x, place.y);
        const handle = field.startHandleItem;
        verify(handle);
        compare(field.selectionHandles.toolbar, null);
        wait(600);
        testCase.tap(handle, 11, 11);
        verify(testCase.toolbarOf(field.selectionHandles));
        compare(testCase.shownLabels(field.selectionHandles), "Paste, Select all");
        wait(600);
        testCase.tap(field.startHandleItem, 11, 11);
        compare(field.selectionHandles.toolbar, null);
        compare(field.startHandleItem, null);
    }

    function test_doubleTapShowsIt() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.selectedText, "beta");
        verify(testCase.toolbarOf(field.selectionHandles));
    }

    function test_typingHides() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        verify(field.selectionHandles.toolbar);
        keyClick(Qt.Key_X);
        compare(field.text, "alpha x gamma delta");
        compare(field.selectionHandles.toolbar, null);
    }

    function test_focusLossHides() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        verify(field.selectionHandles.toolbar);
        stage.other.forceActiveFocus();
        compare(field.selectionHandles.toolbar, null);
    }

    // A tap elsewhere in the text takes it away and leaves the cursor's handle
    // (text_selection.dart:2617-2641)
    function test_tapHides() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        verify(field.selectionHandles.toolbar);
        wait(600);
        const place = testCase.middleOf(field, 18);
        testCase.tap(field, place.x, place.y);
        compare(field.selectionHandles.toolbar, null);
        verify(field.startHandleItem);
    }

    // Escape takes the toolbar and leaves the handles (editable_text.dart:5642-5648)
    function test_escapeHides() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        verify(field.selectionHandles.toolbar);
        keyClick(Qt.Key_Escape);
        compare(field.selectionHandles.toolbar, null);
        verify(field.endHandleItem);
        compare(field.selectedText, "beta");
    }

    // Each action does what it says, and takes the toolbar away; Select all keeps it with the
    // buttons of the new selection (editable_text.dart:2766-2990)
    function test_cut() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        testCase.press(field.selectionHandles, "Cut");
        compare(field.text, "alpha  gamma delta");
        compare(field.selectionHandles.toolbar, null);
        compare(field.startHandleItem, null);
        stage.other.paste();
        compare(stage.other.text, "beta");
    }

    // The toolbar never has the focus, so that none comes back that would select the text
    function test_cutWithSelectAllOnFocus() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        field.selectAllOnFocus = true;
        testCase.selectWord(field, 8);
        compare(field.selectedText, "beta");
        testCase.press(field.selectionHandles, "Cut");
        compare(field.text, "alpha  gamma delta");
        verify(field.activeFocus);
        compare(field.selectedText, "");
    }

    function test_copy() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        testCase.press(field.selectionHandles, "Copy");
        compare(field.text, testCase.words);
        compare(field.selectionHandles.toolbar, null);
        // the cursor at the end of the selection on Android, with its handle
        compare(field.selectedText, "");
        compare(field.cursorPosition, 10);
        verify(field.startHandleItem);
        stage.other.paste();
        compare(stage.other.text, "beta");
    }

    function test_paste() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        testCase.press(field.selectionHandles, "Paste");
        compare(field.text, "alpha Clipboard text gamma delta");
        compare(field.selectionHandles.toolbar, null);
        compare(field.startHandleItem, null);
    }

    function test_selectAll() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        testCase.press(field.selectionHandles, "Select all");
        compare(field.selectedText, testCase.words);
        verify(field.selectionHandles.toolbar);
        compare(testCase.shownLabels(field.selectionHandles), "Cut, Copy, Paste");
        verify(field.endHandleItem);
    }

    // Share hands the selected text to the app and keeps the toolbar
    function test_share() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        stage.Theme.selectionShare = true;
        const field = stage.field;
        shareSpy.target = field;
        shareSpy.clear();
        testCase.selectWord(field, 8);
        testCase.press(field.selectionHandles, "Share");
        compare(shareSpy.count, 1);
        compare(shareSpy.signalArguments[0][0], "beta");
        verify(field.selectionHandles.toolbar);
    }

    // White with black labels, or 0xff424242 with white ones, on the default color scheme; the
    // scheme's surface and onSurface on another (text_selection_toolbar.dart:753-768,
    // text_selection_toolbar_text_button.dart:141-162). The field's theme, not the window's.
    function test_colors_data(): list<var> {
        return [
            {
                "tag": "light",
                "brightness": Theme.Light,
                "seed": false,
                "container": "#ffffffff",
                "label": "#ff000000"
            },
            {
                "tag": "dark",
                "brightness": Theme.Dark,
                "seed": false,
                "container": "#ff424242",
                "label": "#ffffffff"
            },
            {
                "tag": "seed",
                "brightness": Theme.Dark,
                "seed": true,
                "container": "",
                "label": ""
            },
            // each role by itself, as the source compares them (text_selection_toolbar.dart:
            // 756-768, text_selection_toolbar_text_button.dart:150-156)
            {
                "tag": "surface set, light",
                "brightness": Theme.Light,
                "seed": false,
                "overrides": {
                    "surface": "#ff102030"
                },
                "container": "#ff102030",
                "label": "#ff000000"
            },
            {
                "tag": "surface set, dark",
                "brightness": Theme.Dark,
                "seed": false,
                "overrides": {
                    "surface": "#ff102030"
                },
                "container": "#ff102030",
                "label": "#ffffffff"
            },
            {
                "tag": "onSurface set, light",
                "brightness": Theme.Light,
                "seed": false,
                "overrides": {
                    "onSurface": "#ffaa3300"
                },
                "container": "#ffffffff",
                "label": "#ffaa3300"
            },
            {
                "tag": "onSurface set, dark",
                "brightness": Theme.Dark,
                "seed": false,
                "overrides": {
                    "onSurface": "#ffffeecc"
                },
                "container": "#ff424242",
                "label": "#ffffeecc"
            }
        ];
    }

    function test_colors(row: var) {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        stage.Theme.brightness = row.brightness;
        if (row.seed)
            stage.Theme.colorSchemeSeed = "#ff6750a4";
        if (row.overrides)
            stage.Theme.colorSchemeOverrides = row.overrides;
        const field = stage.field;
        testCase.selectWord(field, 8);
        const toolbar = testCase.toolbarOf(field.selectionHandles);
        verify(toolbar);
        const container = toolbar.containerItem as Rectangle;
        const label = toolbar.buttonAt(0).labelItem as Text;
        const scheme = field.Theme.colorScheme;
        verify(Qt.colorEqual(container.color, row.seed ? scheme.surface : row.container), container.color);
        verify(Qt.colorEqual(label.color, row.seed ? scheme.onSurface : row.label), label.color);
    }

    // The menu of the desktop takes the roles set for the field, not the window's
    function test_menuTakesTheFieldsOverrides_data(): list<var> {
        return [
            {
                "tag": "light",
                "brightness": Theme.Light
            },
            {
                "tag": "dark",
                "brightness": Theme.Dark
            }
        ];
    }

    function test_menuTakesTheFieldsOverrides(row: var) {
        const stage = createStage(Theme.Linux, Theme.StyleControls);
        stage.Theme.brightness = row.brightness;
        stage.Theme.colorSchemeOverrides = {
            surface: "#ff102030"
        };
        const field = stage.field;
        const place = testCase.middleOf(field, 8);
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        const menu = testCase.menuOf(field.selectionHandles);
        verify(menu);
        const container = menu.containerItem as Rectangle;
        verify(Qt.colorEqual(container.color, "#ff102030"), container.color);
        // without them the scheme's own again, while it shows
        stage.Theme.colorSchemeOverrides = {};
        verify(Qt.colorEqual(container.color, field.Theme.colorScheme.surface), container.color);
        verify(!Qt.colorEqual(container.color, "#ff102030"));
    }

    // 8 above the selection, centered on it (text_selection_toolbar.dart:84-110)
    function test_above() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.lower;
        testCase.selectWord(field, 13);
        compare(field.selectedText, "gamma");
        const toolbar = testCase.toolbarOf(field.selectionHandles);
        verify(toolbar);
        const overlay = toolbar.parent;
        fuzzyCompare(toolbar.y + toolbar.height, testCase.selectionTopIn(field, overlay) - 8, 0.01);
        compare(toolbar.height, 44);
        const selection = field.selectionItem;
        const middle = selection.mapToItem(overlay, selection.width / 2, 0).x;
        fuzzyCompare(toolbar.x + toolbar.width / 2, middle, 0.01);
        // the container is the bar, as high as it, and each button too
        compare(toolbar.containerItem.height, 44);
        compare(toolbar.buttonAt(0).height, 44);
        verify(toolbar.buttonAt(0).width >= 48);
    }

    // Below the selection where the bar does not fit above it with 8 to spare, 20 below its
    // bottom (text_selection_toolbar.dart:76, :86-92)
    function test_below() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        const toolbar = testCase.toolbarOf(field.selectionHandles);
        verify(toolbar);
        const overlay = toolbar.parent;
        const selection = field.selectionItem;
        const bottom = selection.mapToItem(overlay, 0, selection.height).y;
        fuzzyCompare(toolbar.y, bottom + 20, 0.01);
    }

    // The middle of a field's text between two positions, in an item
    function middleIn(field: TextField, start: int, end: int, item: Item): real {
        const middle = (field.positionToRectangle(start).x + field.positionToRectangle(end).x) / 2;
        return field.mapToItem(item, middle, 0).x;
    }

    // At least 8 from the window's sides (text_selection_toolbar.dart:96-98). Where the toolbar
    // would cross a side follows from the field's text and the toolbar's width, which the font
    // decides.
    function test_edgeMargins() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.lower;
        field.x = -10;
        testCase.selectWord(field, 2);
        compare(field.selectedText, "alpha");
        const toolbar = testCase.toolbarOf(field.selectionHandles);
        verify(toolbar);
        verify(testCase.middleIn(field, 0, 5, stage) - toolbar.width / 2 < 8);
        compare(toolbar.x, 8);
        // it follows the field: with the word in the middle of the window, it is centered on it
        field.x += stage.width / 2 - testCase.middleIn(field, 0, 5, stage);
        wait(0);
        fuzzyCompare(toolbar.x + toolbar.width / 2, stage.width / 2, 0.01);
        wait(600);
        // a word so near the right side that the toolbar, as wide as before with the same
        // buttons, would end 8 beyond the margin
        field.x += stage.width - toolbar.width / 2 - testCase.middleIn(field, 17, 22, stage);
        testCase.selectWord(field, 19);
        compare(field.selectedText, "delta");
        compare(testCase.shownLabels(field.selectionHandles), "Cut, Copy, Paste, Select all");
        // a new one: the magnifier of the long press took the other away (flutter:
        // widgets/text_selection.dart:1174-1181)
        const again = testCase.toolbarOf(field.selectionHandles);
        verify(again);
        fuzzyCompare(again.x + again.width, stage.width - 8, 0.01);
    }

    // It fades in over 150 ms (flutter: widgets/text_selection.dart:1588)
    function test_fadesIn() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 8);
        const toolbar = field.selectionHandles.toolbar;
        verify(toolbar);
        verify(toolbar.opacity < 1);
        tryCompare(toolbar, "opacity", 1, 1000);
    }

    // In a window of 280 four buttons and "more" remain; the more button opens a column with
    // the rest and a back button below it (text_selection_toolbar.dart:452-630)
    function test_overflow() {
        testCase.skipUnlessOwnClipboard();
        const window = createTemporaryObject(narrowComponent, testCase) as NarrowWindow;
        verify(window);
        window.Theme.platform = Theme.Android;
        window.Theme.selectionControls = Theme.StyleControls;
        window.Theme.selectionShare = true;
        window.show();
        tryCompare(window, "visible", true);
        const field = window.field;
        field.selectAll();
        field.copy();
        testCase.selectWord(field, 8);
        const handles = field.selectionHandles;
        const toolbar = testCase.toolbarOf(handles);
        verify(toolbar);
        compare(testCase.shownLabels(handles), "Cut, Copy, Paste, Share");
        const more = toolbar.overflowItem;
        verify(more);
        compare(more.width, 48);
        // after the buttons, at the end of the bar
        fuzzyCompare(more.mapToItem(toolbar, 0, 0).x + more.width, toolbar.width, 0.01);
        const bottom = toolbar.y + toolbar.height;

        testCase.tap(more, more.width / 2, more.height / 2);
        compare(testCase.shownLabels(handles), "Select all");
        tryCompare(toolbar, "height", 96, 1000);
        // the trailing edge stays, and the back button is below the column of a toolbar above
        // its anchor
        fuzzyCompare(toolbar.y + toolbar.height, bottom, 0.01);
        const selectAll = toolbar.buttonAt(4);
        verify(more.mapToItem(toolbar, 0, 0).y >= selectAll.mapToItem(toolbar, 0, 0).y + selectAll.height - 0.01);

        testCase.tap(more, more.width / 2, more.height / 2);
        compare(testCase.shownLabels(handles), "Cut, Copy, Paste, Share");
        tryCompare(toolbar, "height", 44, 1000);
    }

    // A scroll of the text puts the toolbar away; at its end it comes back where the selection
    // is in view (editable_text.dart:4344-4422)
    function test_scroll() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.multiline;
        const edit = field.editor;
        const place = edit.positionToRectangle(12);
        testCase.longPress(edit, place.x + 1, place.y + place.height / 2);
        compare(edit.selectedText, "line");
        const handles = field.selectionHandles;
        verify(handles.toolbar);
        const flickable = field.flickable;
        // down, until the selection is out of view: it stays away
        flickable.flick(0, -1500);
        tryCompare(flickable, "moving", true, 1000);
        compare(handles.toolbar, null);
        tryCompare(flickable, "moving", false, 3000);
        wait(50);
        compare(handles.toolbar, null);
        // back up: it comes back
        flickable.flick(0, 1500);
        tryCompare(flickable, "moving", false, 3000);
        tryVerify(() => handles.toolbar !== null, 1000);
    }

    // A long press on a SelectableText: Copy and Select all, no Cut, no Paste
    function test_selectableText() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const text = stage.readable;
        const place = text.positionToRectangle(8);
        testCase.longPress(text, place.x + 1, place.y + place.height / 2);
        compare(text.selectedText, "beta");
        compare(testCase.shownLabels(text.selectionHandles), "Copy, Select all");
    }

    // A secondary click with the mouse on Android shows the toolbar at the pointer, without
    // handles, and a click takes it away (text_selection.dart:2891-2946, :2617-2641)
    function test_mouseOnATouchPlatform() {
        const stage = createStage(Theme.Android, Theme.StyleControls);
        const field = stage.lower;
        const place = testCase.middleOf(field, 8);
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        verify(field.activeFocus);
        compare(field.cursorPosition, 8);
        const toolbar = testCase.toolbarOf(field.selectionHandles);
        verify(toolbar);
        compare(field.startHandleItem, null);
        const pointer = field.mapToItem(toolbar.parent, place.x, place.y);
        fuzzyCompare(toolbar.y + toolbar.height, pointer.y - 8, 0.01);
        compare(testCase.shownLabels(field.selectionHandles), "Paste, Select all");
        // a second one takes it away
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        compare(field.selectionHandles.toolbar, null);
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        verify(field.selectionHandles.toolbar);
        mouseClick(field, place.x, place.y);
        wait(0);
        compare(field.selectionHandles.toolbar, null);
    }

    // The menu of a secondary click on the platforms of a pointer, at the pointer, with the
    // platform's buttons; what the click does to the selection (text_selection.dart:2891-2946).
    // macOS has cupertino_ui's menu: tst_macosselection.qml
    function test_menu_data(): list<var> {
        return [
            {
                "tag": "linux",
                "platform": Theme.Linux,
                "labels": "Cut, Copy, Paste, Select all",
                "outside": "beta"
            },
            {
                "tag": "windows",
                "platform": Theme.Windows,
                "labels": "Cut, Copy, Paste, Select all",
                "outside": "beta"
            }
        ];
    }

    function test_menu(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.field;
        field.forceActiveFocus();
        field.select(6, 10);
        const place = testCase.middleOf(field, 8);
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        compare(field.selectedText, "beta");
        const menu = testCase.menuOf(field.selectionHandles);
        verify(menu);
        compare(testCase.shownLabels(field.selectionHandles), row.labels);
        compare(field.startHandleItem, null);
        // its corner at the pointer
        const pointer = field.mapToItem(menu.parent, place.x, place.y);
        // (a mouse event of a test has whole coordinates)
        fuzzyCompare(menu.x, pointer.x, 0.5);
        fuzzyCompare(menu.y, pointer.y, 0.5);
        compare(menu.width, 222);
        // buttons span it, 28 high with the compact density of a pointer's platform
        compare(menu.buttonAt(0).width, 222);
        compare(menu.buttonAt(0).height, 28);

        // outside the selection: macOS selects the word there, the others leave the selection
        // of a text with the focus and turn the menu off, then on
        const other = testCase.middleOf(field, 13);
        mouseClick(field, other.x, other.y, Qt.RightButton);
        wait(0);
        if (row.platform !== Theme.MacOS) {
            compare(field.selectionHandles.toolbar, null);
            mouseClick(field, other.x, other.y, Qt.RightButton);
            wait(0);
        }
        compare(field.selectedText, row.outside);
        verify(testCase.menuOf(field.selectionHandles));
    }

    // Without the focus a secondary click on Linux puts the cursor at the pointer
    function test_menuWithoutFocus() {
        const stage = createStage(Theme.Linux, Theme.StyleControls);
        const field = stage.field;
        const place = testCase.middleOf(field, 13);
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        verify(field.activeFocus);
        compare(field.cursorPosition, 13);
        compare(testCase.shownLabels(field.selectionHandles), "Paste, Select all");
    }

    // Escape, an action and a press outside close it; the press reaches what it is on
    function test_menuCloses() {
        const stage = createStage(Theme.Linux, Theme.StyleControls);
        const field = stage.field;
        field.forceActiveFocus();
        field.select(6, 10);
        const place = testCase.middleOf(field, 8);
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        verify(field.selectionHandles.toolbar);
        keyClick(Qt.Key_Escape);
        compare(field.selectionHandles.toolbar, null);
        compare(field.selectedText, "beta");

        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        testCase.click(field.selectionHandles, "Copy");
        compare(field.selectionHandles.toolbar, null);
        compare(field.selectedText, "beta");
        verify(field.activeFocus);

        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        verify(field.selectionHandles.toolbar);
        mouseClick(stage.other, 20, stage.other.height / 2);
        wait(0);
        compare(field.selectionHandles.toolbar, null);
        verify(stage.other.activeFocus);
    }

    // Moved in from the window's right and bottom edges by what it would reach closer than 8
    // (flutter: widgets/desktop_text_selection_toolbar_layout_delegate.dart:38-48)
    function test_menuAtTheEdge() {
        const stage = createStage(Theme.Linux, Theme.StyleControls);
        const field = stage.lower;
        field.x = stage.width - field.width;
        field.y = 360;
        field.forceActiveFocus();
        const place = testCase.middleOf(field, 18);
        mouseClick(field, place.x, place.y, Qt.RightButton);
        wait(0);
        const menu = testCase.menuOf(field.selectionHandles);
        verify(menu);
        compare(menu.x + menu.width, stage.width - 8);
        compare(menu.y + menu.height, stage.height - 8);
    }

    // A finger on Linux and Windows (macOS: tst_macosselection.qml): a double tap and the end of a long press show the
    // pointer's menu at the top of the selection, in its middle, without handles; a tap takes it
    // away (text_selection.dart:2461-2541, :2748-2793, :2871-2876, :2953-2960;
    // desktop_text_selection_toolbar.dart; desktopTextSelectionHandleControls draws no handles)
    function test_touchOnDesktopPlatforms_data(): list<var> {
        return [
            {
                "tag": "linux",
                "platform": Theme.Linux,
                "labels": "Cut, Copy, Paste, Select all"
            },
            {
                "tag": "windows",
                "platform": Theme.Windows,
                "labels": "Cut, Copy, Paste, Select all"
            }
        ];
    }

    function test_touchOnDesktopPlatforms(row: var) {
        const stage = createStage(row.platform, Theme.StyleControls);
        const field = stage.lower;
        const place = testCase.middleOf(field, 13);
        testCase.doubleTap(field, place.x, place.y);
        compare(field.selectedText, "gamma");
        const menu = testCase.menuOf(field.selectionHandles);
        verify(menu);
        compare(testCase.shownLabels(field.selectionHandles), row.labels);
        compare(menu.buttonAt(0).height, 28);
        compare(field.startHandleItem, null);
        compare(field.endHandleItem, null);
        // its corner at the middle of the selection's top (text_selection_toolbar_anchors.dart:
        // 26-35)
        const selection = field.selectionItem;
        const anchor = selection.mapToItem(menu.parent, selection.width / 2, 0);
        fuzzyCompare(menu.x, anchor.x, 0.01);
        fuzzyCompare(menu.y, anchor.y, 0.01);
        // a tap takes it away
        wait(600);
        testCase.tap(field, place.x, place.y);
        compare(field.selectionHandles.toolbar, null);
        // the end of a long press shows it again
        wait(600);
        testCase.longPress(field, testCase.middleOf(field, 2).x, place.y);
        verify(testCase.menuOf(field.selectionHandles));
        if (row.platform === Theme.MacOS) {
            // a long press in a text with the focus puts the cursor there, as on iOS
            // (text_selection.dart:2752-2781)
            compare(field.selectedText, "");
            compare(testCase.shownLabels(field.selectionHandles), "Paste");
        } else {
            compare(field.selectedText, "alpha");
        }
    }

    // Fuchsia: the Material handles, and the buttons of a finger in the pointer's menu at the
    // middle of the selection's top (adaptive_text_selection_toolbar.dart:267-281, :329-332)
    function test_fuchsia() {
        const stage = createStage(Theme.Fuchsia, Theme.StyleControls);
        const field = stage.field;
        testCase.selectWord(field, 13);
        compare(field.selectedText, "gamma");
        verify(field.startHandleItem);
        verify(field.endHandleItem);
        const menu = testCase.menuOf(field.selectionHandles);
        verify(menu);
        compare(menu.width, 222);
        compare(testCase.shownLabels(field.selectionHandles), "Cut, Copy, Paste, Select all");
        const selection = field.selectionItem;
        const anchor = selection.mapToItem(menu.parent, selection.width / 2, 0);
        fuzzyCompare(menu.x, anchor.x, 0.01);
        fuzzyCompare(menu.y, anchor.y, 0.01);
        // the buttons of a finger, 48 high, as wide as their labels, in the middle of the
        // menu's column, with the toolbar's paddings
        const cut = menu.buttonAt(0);
        compare(cut.desktop, false);
        compare(cut.height, 48);
        verify(cut.width < 222);
        fuzzyCompare(cut.x + cut.width / 2, 111, 0.01);
        compare(menu.height, 4 * 48);
        compare(cut.leftPadding, 14.5);
        compare(cut.rightPadding, 9.5);
    }

    // The buttons' texts set their own size, which the scaler of the MediaQuery scales as any
    // Text's (flutter 3.47.9: widgets/text.dart:750): 14 in material_ui's buttons, 15 and 14
    // in cupertino_ui's
    function test_buttonTextScale_data(): list<var> {
        return [
            {
                "tag": "2",
                "scale": 2,
                "material": 28,
                "cupertino": 30,
                "desktop": 28
            },
            {
                "tag": "1.3",
                "scale": 1.3,
                "material": 18,
                "cupertino": 20,
                "desktop": 18
            },
            {
                "tag": "1",
                "scale": 1,
                "material": 14,
                "cupertino": 15,
                "desktop": 14
            }
        ];
    }

    function test_buttonTextScale(row: var) {
        const buttons = createTemporaryObject(scaledButtonsComponent, testCase, {
            "factor": row.scale
        }) as ScaledButtons;
        verify(buttons);
        compare(buttons.material.font.pixelSize, row.material);
        compare((buttons.cupertino.contentItem.children[0] as Text).font.pixelSize, row.cupertino);
        compare((buttons.desktop.contentItem as Text).font.pixelSize, row.desktop);
    }

    name: "TextSelectionToolbar"
    when: windowShown
    width: 400
    height: 400

    SignalSpy {
        id: shareSpy

        signalName: "shareRequested"
    }

    component Stage: Rectangle {
        property alias field: field
        property alias other: other
        property alias lower: lower
        property alias readable: readable
        property alias multiline: multiline
        property alias source: source

        width: 400
        height: 400
        color: Theme.colorScheme.surface
        Theme.brightness: Theme.Light

        TextField {
            id: field

            x: 20
            y: 10
            width: 300
            text: testCase.words
        }

        TextField {
            id: other

            x: 20
            y: 330
            width: 300
        }

        TextField {
            id: lower

            x: 20
            y: 260
            width: 300
            text: testCase.words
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
            y: 80
            width: 300
            maxLines: 2
            text: "line one\nline two\nline three\nline four"
        }

        TextInput {
            id: source

            visible: false
            text: "Clipboard text"
        }
    }

    component ScaledButtons: Item {
        property alias material: materialButton
        property alias cupertino: cupertinoButton
        property alias desktop: desktopButton
        property real factor: 1

        Theme.textScale: factor

        TextSelectionToolbarButton {
            id: materialButton

            text: "Copy"
        }

        CupertinoTextSelectionToolbarButton {
            id: cupertinoButton

            text: "Copy"
        }

        CupertinoDesktopTextSelectionToolbarButton {
            id: desktopButton

            text: "Copy"
        }
    }

    Component {
        id: scaledButtonsComponent

        ScaledButtons {}
    }

    component NarrowWindow: Window {
        property alias field: narrowField

        width: 280
        height: 200

        TextField {
            id: narrowField

            x: 20
            y: 100
            width: 240
            text: testCase.words
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: narrowComponent

        NarrowWindow {}
    }
}
