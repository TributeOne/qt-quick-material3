// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// MultilineTextField: that with one line its parts are where TextField has them, whose places
// are tested against the reference; the height it has from its lines and the one it is given;
// the hint, the highlight over several lines, the cursor, the keys and a press beside the text.
// What the editor does with its lines is tested in tst_editorlines.cpp, the scrolling in
// tst_multilinetextfieldscroll.cpp, what assistive technology is told in
// tst_multilinetextfieldaccessible.cpp.
//
// The texts are set in Roboto, the family of the reference: 14.844 above and 3.906 below the
// baseline at the 16 px of bodyLarge, so that a line of 24 has 2.625 above its letters.
TestCase {
    id: testCase

    component Stage: Rectangle {
        width: 320
        height: 400
        color: Theme.colorScheme.surface
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
    }

    readonly property real leading: 2.625
    readonly property real placeTolerance: 0.02

    function createStage(platform: int): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        // Qt Quick hovers what lies where it last saw a pointer
        mouseMove(stage, stage.width - 2, 1);
        return stage;
    }

    function createField(stage: Item, properties: var): MultilineTextField {
        const field = createTemporaryObject(fieldComponent, stage, properties) as MultilineTextField;
        verify(field);
        return field;
    }

    function createLine(stage: Item, properties: var): TextField {
        const field = createTemporaryObject(lineComponent, stage, properties) as TextField;
        verify(field);
        return field;
    }

    function near(actual: real, expected: real, what: string) {
        fuzzyCompare(actual, expected, testCase.placeTolerance, what);
    }

    function compareRect(actual: rect, expected: rect, what: string) {
        near(actual.x, expected.x, what + " x");
        near(actual.y, expected.y, what + " y");
        near(actual.width, expected.width, what + " width");
        near(actual.height, expected.height, what + " height");
    }

    function rectOf(item: Item, other: Item): rect {
        return item.mapToItem(other, Qt.rect(0, 0, item.width, item.height));
    }

    function lines(count: int): string {
        return Array.from({
            length: count
        }, (_, i) => "Line " + (i + 1)).join("\n");
    }

    function cursorOf(field: MultilineTextField): TextFieldCursor {
        const children = field.editor.children;
        for (let i = 0; i < children.length; ++i) {
            if (children[i] instanceof TextFieldCursor)
                return children[i] as TextFieldCursor;
        }
        return null;
    }

    // The cursor in a line of 24, and above the line what the platform adds
    function compareCaret(field: MultilineTextField, line: int, above: real) {
        const cursor = testCase.cursorOf(field);
        verify(cursor);
        const caret = cursor.caretItem;
        verify(caret.visible);
        const box = testCase.rectOf(caret, field.flickable.contentItem);
        testCase.near(box.y, line * 24 - above, "caret y in line " + line);
        compare(box.height, 24 + 2 * above);
        compare(box.width, 2);
    }

    // With one line every part is where TextField has it, at rest and with the focus
    function test_asTextField_data(): list<var> {
        return [
            {
                "tag": "underline, label, ios",
                "platform": Theme.IOS,
                "properties": {
                    "labelText": "Label"
                }
            },
            {
                "tag": "outline, hint, macos",
                "platform": Theme.MacOS,
                "properties": {
                    "border": TextField.Outline,
                    "placeholderText": "Hint"
                }
            },
            {
                "tag": "filled, error, android",
                "platform": Theme.Android,
                "properties": {
                    "filled": true,
                    "labelText": "Label",
                    "errorText": "Error text"
                }
            },
            {
                "tag": "outline, icons, mirrored, ios",
                "platform": Theme.IOS,
                "mirrored": true,
                "properties": {
                    "border": TextField.Outline,
                    "labelText": "Label",
                    "prefixIcon": "menu",
                    "suffixIcon": "close"
                }
            },
            {
                "tag": "filled, text, helper, disabled, macos",
                "platform": Theme.MacOS,
                "properties": {
                    "enabled": false,
                    "filled": true,
                    "labelText": "Label",
                    "text": "Input text",
                    "helperText": "Supporting text"
                }
            }
        ];
    }

    function test_asTextField(row: var) {
        const stage = createStage(row.platform);
        const one = createLine(stage, row.properties);
        const several = createField(stage, row.properties);
        one.LayoutMirroring.enabled = several.LayoutMirroring.enabled = row.mirrored === true;
        compare(several.implicitHeight, one.implicitHeight);
        near(several.baselineOffset, one.baselineOffset, "baseline");
        compareParts(several, partsOf(one), "");
        if (!one.enabled)
            return;
        // and with the focus, one after the other
        one.forceActiveFocus();
        waitUntilFloated(one.labelItem, one.indicatorItem, one.border);
        const expected = partsOf(one);
        several.forceActiveFocus();
        waitUntilFloated(several.labelItem, several.indicatorItem, several.border);
        compareParts(several, expected, "focused ");
    }

    // The label is up and the underline is drawn as wide as with the focus
    function waitUntilFloated(label: Item, indicator: Item, border: int) {
        if (label)
            tryCompare(label, "height", 12);
        if (border === TextField.Underline)
            tryCompare(indicator, "height", 2);
    }

    function partsOf(field: Item): var {
        const places = {};
        for (const name of ["background", "labelItem", "inputItem", "supportingItem", "prefixIconItem", "suffixIconItem", "indicatorItem"]) {
            if (field[name])
                places[name] = rectOf(field[name], field);
        }
        return places;
    }

    function compareParts(field: MultilineTextField, expected: var, what: string) {
        const actual = partsOf(field);
        compare(Object.keys(actual), Object.keys(expected));
        for (const name in expected)
            compareRect(actual[name], expected[name], what + name);
    }

    function test_colors() {
        const stage = createStage(Theme.IOS);
        const s = stage.Theme.colorScheme;
        const field = createField(stage, {
            "filled": true,
            "placeholderText": "Hint",
            "text": "x"
        });
        compare(field.editor.color, s.onSurface);
        compare(field.fillColor, s.surfaceContainerHighest);
        compare((field.background as Rectangle).color, s.surfaceContainerHighest);
        compare(field.placeholderTextColor, s.onSurfaceVariant);
        compare((field.hintItem as Text).color, s.onSurfaceVariant);
        compare(field.editor.selectionColor.a, 0);
        field.enabled = false;
        compare(Math.round(field.editor.color.a * 255), 97); // 0.38
        verify(!field.editor.enabled);
    }

    // As high as the text, between minLines and maxLines (flutter: rendering/editable.dart:
    // 2416-2424), and at least as high as the hint (input_decorator.dart:1099-1103)
    function test_height_data(): list<var> {
        return [
            {
                "tag": "no lines",
                "text": "",
                "lines": 1
            },
            {
                "tag": "one",
                "text": "a",
                "lines": 1
            },
            {
                "tag": "three",
                "text": "a\nb\nc",
                "lines": 3
            },
            {
                "tag": "an empty one at the end",
                "text": "a\n",
                "lines": 2
            },
            {
                "tag": "no limit",
                "text": "a\nb\nc\nd\ne\nf\ng",
                "lines": 7
            },
            {
                "tag": "at most",
                "text": "a\nb\nc\nd\ne\nf\ng",
                "maxLines": 4,
                "lines": 4,
                "scrolls": true
            },
            {
                "tag": "exactly at most",
                "text": "a\nb\nc\nd",
                "maxLines": 4,
                "lines": 4
            },
            {
                "tag": "at least",
                "text": "a",
                "minLines": 3,
                "lines": 3
            },
            {
                "tag": "between",
                "text": "a\nb\nc",
                "minLines": 2,
                "maxLines": 4,
                "lines": 3
            },
            {
                "tag": "wrapped",
                "text": "a text that is too long for one line of the field",
                "lines": 2
            },
            {
                "tag": "a word longer than the line",
                "text": "x".repeat(50),
                "lines": 2
            },
            {
                "tag": "hint of two lines",
                "hint": "a hint that is too long for one line of the field",
                "text": "",
                "lines": 2
            },
            {
                "tag": "hint of two lines, text of one",
                "hint": "a hint that is too long for one line of the field",
                "text": "a",
                "lines": 2
            },
            {
                "tag": "hint of three lines, two allowed",
                "hint": "one\ntwo\nthree",
                "text": "",
                "maxLines": 2,
                "lines": 2
            }
        ];
    }

    function test_height(row: var) {
        const stage = createStage(Theme.IOS);
        for (const border of [TextField.Underline, TextField.Outline]) {
            const properties = {
                "border": border,
                "labelText": "Label",
                "text": row.text,
                "placeholderText": row.hint ?? ""
            };
            if (row.minLines !== undefined)
                properties.minLines = row.minLines;
            if (row.maxLines !== undefined)
                properties.maxLines = row.maxLines;
            const field = createField(stage, properties);
            // 56 with one line, and 24 for each further one
            compare(field.implicitHeight, 56 + (row.lines - 1) * 24);
            compare(field.height, field.implicitHeight);
            compare(field.inputItem.height, row.lines * 24);
            compare(field.inputItem.y, border === TextField.Outline ? 16 : 24);
            compare(field.flickable.clip, row.scrolls === true);
            compare(field.flickable.contentY, 0);
        }
    }

    // The same text, typed and taken away
    function test_growsWithTheText() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "labelText": "Label",
            "maxLines": 3
        });
        field.forceActiveFocus();
        compare(field.height, 56);
        for (const height of [80, 104, 104, 104]) {
            keyClick(Qt.Key_A);
            keyClick(Qt.Key_Return);
            compare(field.height, height);
            compare(field.flickable.height, height - 32);
        }
        compare(field.editor.lineCount, 5);
        compare(field.flickable.contentHeight, 120);
        for (let i = 0; i < 4; ++i) {
            keyClick(Qt.Key_Backspace);
            keyClick(Qt.Key_Backspace);
        }
        compare(field.text, "");
        compare(field.height, 56);
        compare(field.flickable.contentY, 0);
    }

    // At a text scale the lines are bodyLarge's, the multiple of the scaled size before it is
    // rounded (flutter 3.47.9: painting/text_style.dart:1419-1420): 26 at 1.1 (17.6 * 1.5),
    // where the font has 18, for the decoration and the editor's own layout alike; a size of
    // the app's keeps the multiple of that size
    function test_linesAtATextScale() {
        const stage = createStage(Theme.IOS);
        stage.Theme.textScale = 1.1;
        const field = createField(stage, {
            "text": "one\ntwo"
        });
        compare(field.editor.font.pixelSize, 18);
        compare(field.editor.lineCount, 2);
        compare(field.inputItem.height, 52);
        compare(field.editor.contentHeight, 52);
        field.font.pixelSize = 20;
        compare(field.inputItem.height, 60);
        compare(field.editor.contentHeight, 60);
    }

    // At the text scale 0 the font has one pixel, the least Qt draws, and the lines are the
    // multiple of that pixel: bodyLarge's 1.5 gives lines of 2 (decision 0026; the source draws
    // nothing there). A change in the second paragraph finds both where they are.
    function test_linesAtTextScaleZero() {
        const stage = createStage(Theme.IOS);
        stage.Theme.textScale = 0;
        const field = createField(stage, {
            "text": "one\ntwo"
        });
        compare(field.editor.font.pixelSize, 1);
        field.editor.insert(field.length, " more");
        compare(field.text, "one\ntwo more");
        compare(field.editor.lineCount, 2);
        compare(field.editor.contentHeight, 4);
        const first = field.editor.positionToRectangle(0);
        const second = field.editor.positionToRectangle(6);
        verify(isFinite(first.y) && isFinite(second.y), first.y + " " + second.y);
        compare(second.y - first.y, 2);
        compare(field.editor.positionAt(0, second.y + 1), 4);
    }

    // A field with a height of its own: the text begins at the top of the content padding, or
    // in the middle where that is higher (input_decorator.dart:1177-1197, :1222-1236 with
    // TextAlignVertical.top), and scrolls in what is left of the container
    function test_ownHeight_data(): list<var> {
        return [
            {
                "tag": "outline, ios, short",
                "platform": Theme.IOS,
                "border": TextField.Outline,
                "lines": 2,
                "y": 20,
                "height": 48
            },
            {
                "tag": "outline, ios, long",
                "platform": Theme.IOS,
                "border": TextField.Outline,
                "lines": 30,
                "y": 16,
                "height": 168
            },
            {
                "tag": "outline, macos, short",
                "platform": Theme.MacOS,
                "border": TextField.Outline,
                "lines": 2,
                "y": 16,
                "height": 48
            },
            {
                "tag": "outline, macos, long",
                "platform": Theme.MacOS,
                "border": TextField.Outline,
                "lines": 30,
                "y": 12,
                "height": 176
            },
            {
                "tag": "underline, ios, short",
                "platform": Theme.IOS,
                "border": TextField.Underline,
                "lines": 2,
                "y": 8,
                "height": 48
            },
            {
                "tag": "underline, ios, long",
                "platform": Theme.IOS,
                "border": TextField.Underline,
                "lines": 30,
                "y": 8,
                "height": 184
            }
        ];
    }

    function test_ownHeight(row: var) {
        const stage = createStage(row.platform);
        const field = createField(stage, {
            "border": row.border,
            "height": 200,
            "text": lines(row.lines)
        });
        compareRect(rectOf(field.background, field), Qt.rect(0, 0, 280, 200), "container");
        near(field.inputItem.y, row.y, "input y");
        near(field.inputItem.height, row.height, "input height");
        compare(field.flickable.contentHeight, row.lines * 24);
        // the error text takes its part of the height
        field.errorText = "Error text";
        wait(250);
        compareRect(rectOf(field.background, field), Qt.rect(0, 0, 280, 180), "container above an error");
        compare(field.supportingItem.mapToItem(field, 0, 0).y, 184);
        near(field.inputItem.height, row.lines === 2 ? 48 : row.height - 20, "input height above an error");
        // and the hint is where the text is
        field.text = "";
        field.errorText = "";
        field.placeholderText = "Hint";
        wait(250);
        compare(field.hintItem.y, field.inputItem.y);
        near(field.hintItem.y, row.platform === Theme.IOS ? (row.border === TextField.Outline ? 20 : 8) : 16, "hint y");
    }

    // The label rests in the middle of the container, whatever its height
    // (input_decorator.dart:1563, centerLayout())
    function test_labelOfAHighField() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "labelText": "Label",
            "height": 200
        });
        compare(field.labelItem.y, 92);
        field.forceActiveFocus();
        tryCompare(field.labelItem, "y", 8);
    }

    // The lines are 24 high, with the letters in their middle, and the cursor is on its line
    function test_linesAndCursor_data(): list<var> {
        return [
            {
                "tag": "ios",
                "platform": Theme.IOS,
                "above": 1
            },
            {
                "tag": "android",
                "platform": Theme.Android,
                "above": 0
            }
        ];
    }

    function test_linesAndCursor(row: var) {
        const stage = createStage(row.platform);
        const field = createField(stage, {
            "filled": true
        });
        field.forceActiveFocus();
        testCase.compareCaret(field, 0, row.above);
        field.text = "a\nb\nc";
        for (let line = 0; line < 3; ++line) {
            field.editor.cursorPosition = line * 2;
            near(field.editor.cursorRectangle.y, line * 24 + testCase.leading, "letters of line " + line);
            testCase.compareCaret(field, line, row.above);
        }
        // a line with letters of a higher font stays where it is, and so does its cursor
        field.text = "a\nनमस्ते ไทย\nc";
        field.editor.cursorPosition = 4;
        testCase.compareCaret(field, 1, row.above);
        field.editor.cursorPosition = field.length;
        testCase.compareCaret(field, 2, row.above);
        compare(field.flickable.contentHeight, 72);
        field.errorText = "Wrong";
        compare((cursorOf(field).caretItem as Rectangle).color, stage.Theme.colorScheme.error);
    }

    // cursorHeight, in the middle of the line the cursor is in, as in TextField. 0: not set, the
    // line's height, which is 30 for a font of 20.
    function test_cursorHeight_data(): list<var> {
        const rows = [];
        for (const cursor of [0, 12, 40]) {
            for (const [name, platform, above] of [["ios", Theme.IOS, 1], ["android", Theme.Android, 0]])
                rows.push({
                    "tag": name + " " + cursor,
                    "platform": platform,
                    "cursor": cursor,
                    "above": above
                });
        }
        return rows;
    }

    function test_cursorHeight(row: var) {
        const stage = createStage(row.platform);
        const field = createField(stage, {
            "text": "a\nb"
        });
        field.font.pixelSize = 20;
        const cursor = row.cursor > 0 ? row.cursor : 30;
        if (row.cursor > 0)
            field.cursorHeight = row.cursor;
        field.forceActiveFocus();
        field.editor.cursorPosition = 2;
        const caret = testCase.cursorOf(field).caretItem;
        verify(caret.visible);
        const box = testCase.rectOf(caret, field.flickable.contentItem);
        near(box.y, 30 + (30 - cursor) / 2 - row.above, "y");
        compare(box.height, cursor + 2 * row.above);
        compare(field.inputItem.height, 60);
    }

    // How far a page scrolls for the cursor
    function scrolledFor(cursorHeight: real): real {
        const page = createTemporaryObject(pageComponent, testCase.parent) as Flickable;
        verify(page);
        const field = page.contentItem.children[0] as MultilineTextField;
        field.cursorHeight = cursorHeight;
        field.forceActiveFocus();
        wait(300);
        verify(page.contentY > 0);
        return page.contentY;
    }

    // The page scrolls for the cursor, which is not less than the line there
    function test_cursorHeightInView() {
        const line = testCase.scrolledFor(24);
        fuzzyCompare(testCase.scrolledFor(12), line, 0.5);
        fuzzyCompare(testCase.scrolledFor(40) - line, 8, 0.5);
    }

    // The highlight: three boxes at most, which meet without a gap. The first line of the text
    // begins at its letters, the last one ends with its line, and between two lines the edge is
    // in the middle of what is free there (Skia's TextLine.cpp:1278-1290). A line that is
    // selected beyond its end goes on as far as the longest one (Skia's TextLine.cpp:1405-1424)
    function boxesOf(field: MultilineTextField): list<var> {
        const item = field.selectionItem;
        verify(item);
        const boxes = [];
        for (let i = 0; i < item.children.length; ++i) {
            const box = item.children[i] as Rectangle;
            if (!box.visible)
                continue;
            boxes.push(rectOf(box, field.editor));
            const primary = field.Theme.colorScheme.primary;
            compare(box.color, Qt.rgba(primary.r, primary.g, primary.b, 102 / 255));
        }
        return boxes;
    }

    function test_selection() {
        const stage = createStage(Theme.MacOS);
        const field = createField(stage, {
            "filled": true,
            "text": "first\nthe longest line\n\nlast"
        });
        const x = position => field.editor.positionToRectangle(position).x;
        const longest = x(22);
        const half = testCase.leading / 2;
        field.forceActiveFocus();
        compare(field.selectionItem, null);

        // within a line
        field.editor.select(8, 12);
        let boxes = boxesOf(field);
        compare(boxes.length, 1);
        compareRect(boxes[0], Qt.rect(x(8), 24 + half, x(12) - x(8), 24), "within");
        field.editor.select(1, 3);
        compareRect(boxesOf(field)[0], Qt.rect(x(1), testCase.leading, x(3) - x(1), 24 - half), "within the first");
        field.editor.select(25, 27);
        compareRect(boxesOf(field)[0], Qt.rect(x(25), 72 + half, x(27) - x(25), 24 - half), "within the last");

        // two lines
        field.editor.select(2, 9);
        boxes = boxesOf(field);
        compare(boxes.length, 2);
        compareRect(boxes[0], Qt.rect(x(2), testCase.leading, longest - x(2), 24 - half), "first of two");
        compareRect(boxes[1], Qt.rect(0, 24 + half, x(9), 24), "second of two");

        // all four, the other way round
        field.editor.cursorPosition = 26;
        field.editor.moveCursorSelection(2);
        boxes = boxesOf(field);
        compare(boxes.length, 3);
        compareRect(boxes[0], Qt.rect(x(2), testCase.leading, longest - x(2), 24 - half), "first");
        compareRect(boxes[1], Qt.rect(0, 24 + half, longest, 48), "between");
        compareRect(boxes[2], Qt.rect(0, 72 + half, x(26), 24 - half), "last");
        // the part is the box around them
        compareRect(rectOf(field.selectionItem, field.editor), Qt.rect(0, testCase.leading, longest, 96 - testCase.leading), "all");

        // it follows a text that gets another width
        field.width = 100;
        verify(field.editor.lineCount > 4);
        boxes = boxesOf(field);
        near(boxes[boxes.length - 1].y, (field.editor.lineCount - 1) * 24 + half, "last line of a narrow field");

        // none without the focus (text_field.dart:1750-1751)
        stage.forceActiveFocus();
        compare(field.selectionItem, null);
    }

    function test_selectionFromTheRight() {
        const stage = createStage(Theme.MacOS);
        const field = createField(stage, {
            "filled": true,
            "text": "שלום עולם\nשלום\nעולם"
        });
        field.LayoutMirroring.enabled = true;
        field.forceActiveFocus();
        compare(field.editor.effectiveHorizontalAlignment, TextEdit.AlignRight);
        const right = field.editor.width - 3;
        const x = position => field.editor.positionToRectangle(position).x;
        field.editor.select(2, 17);
        let boxes = boxesOf(field);
        compare(boxes.length, 3);
        near(boxes[0].x, 0, "first to the left edge");
        near(boxes[0].x + boxes[0].width, x(2), "first from its begin");
        compareRect(boxes[1], Qt.rect(0, 24 + testCase.leading / 2, right, 24), "between");
        near(boxes[2].x, x(17), "last to its end");
        near(boxes[2].x + boxes[2].width, right, "last from the right edge");

        // the same letters at the left of a layout that is not mirrored
        field.LayoutMirroring.enabled = false;
        compare(field.editor.effectiveHorizontalAlignment, TextEdit.AlignLeft);
        verify(x(0) < right - 10);
        boxes = boxesOf(field);
        near(boxes[0].x, 0, "first to the left edge, at the left");
        near(boxes[0].x + boxes[0].width, x(2), "first from its begin, at the left");
        near(boxes[2].x, x(17), "last to its end, at the left");

        // and Latin ones at the right
        field.LayoutMirroring.enabled = true;
        field.text = "first\nthe longest line\nlast";
        field.editor.select(2, 24);
        boxes = boxesOf(field);
        near(boxes[0].x, x(2), "first from its begin, at the right");
        near(boxes[0].x + boxes[0].width, right, "first to the right edge");
        near(boxes[2].x, x(23), "last from its begin, at the right");
        near(boxes[2].x + boxes[2].width, x(24), "last to its end, at the right");
    }

    // The source keeps room for the cursor at the end of a line (flutter: rendering/
    // editable.dart:25, :1279, :2279)
    function test_wrapWidth() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "text": "mmmmmmmm"
        });
        const width = field.editor.positionToRectangle(8).x;
        field.width = width + 3;
        compare(field.editor.lineCount, 1);
        field.width = width + 2;
        compare(field.editor.lineCount, 2);
    }

    // Tab and Backtab go on to the next field and write nothing; nothing is selected by them
    // (flutter: widgets/editable_text.dart:4968). Return and Enter begin a line.
    function test_keys() {
        const stage = createStage(Theme.MacOS);
        const before = createLine(stage, {
            "y": 0
        });
        const field = createField(stage, {
            "y": 60,
            "text": "a\nb"
        });
        const after = createField(stage, {
            "y": 200
        });
        before.forceActiveFocus();
        keyClick(Qt.Key_Tab);
        verify(field.activeFocus);
        verify(field.editor.activeFocus);
        compare(field.editor.selectedText, "");
        compare(field.editor.cursorPosition, 3);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        compare(field.text, "a\nb\n\n");
        keyClick(Qt.Key_Tab);
        verify(after.activeFocus);
        compare(field.text, "a\nb\n\n");
        keyClick(Qt.Key_Backtab);
        verify(field.activeFocus);
        keyClick(Qt.Key_Tab, Qt.ShiftModifier);
        verify(before.activeFocus);
        compare(field.text, "a\nb\n\n");
        compare(after.text, "");
        // Escape is for what is around
        field.forceActiveFocus();
        escapes.target = stage;
        escapes.count = 0;
        keyClick(Qt.Key_Escape);
        compare(escapes.count, 1);
    }

    // The field is a focus scope: what gives it the focus gives it to the editor
    function test_focus() {
        const stage = createStage(Theme.MacOS);
        const field = createField(stage, {
            "labelText": "Label"
        });
        verify(!field.activeFocus);
        compare(field.indicatorItem.height, 1);
        field.forceActiveFocus(Qt.TabFocusReason);
        verify(field.editor.activeFocus);
        tryCompare(field.indicatorItem, "height", 2);
        keyClick(Qt.Key_X);
        compare(field.text, "x");
        field.focus = false;
        verify(!field.editor.activeFocus);
        field.focus = true;
        verify(field.editor.activeFocus);
    }

    // A press on the paddings, the label or below the text is one in the text
    function test_pressBeside() {
        const stage = createStage(Theme.MacOS);
        const field = createField(stage, {
            "border": TextField.Outline,
            "labelText": "Label",
            "height": 200,
            "text": "first line\nsecond line"
        });
        const x = position => field.inputItem.x + field.editor.positionToRectangle(position).x;
        // below the last line, at its 7th letter
        mouseClick(field, x(17), 180);
        verify(field.activeFocus);
        compare(field.editor.cursorPosition, 17);
        // above the first one
        mouseClick(field, x(4), 4);
        compare(field.editor.cursorPosition, 4);
        // left of the second one
        mouseClick(field, 5, field.inputItem.y + 36);
        compare(field.editor.cursorPosition, 11);
        // a drag from there selects
        mousePress(field, x(17), 180);
        mouseMove(field, x(14), 170);
        mouseMove(field, x(13), 60);
        compare(field.editor.selectedText, "cond");
        mouseRelease(field, x(13), 60);
        // and Shift goes on from where the cursor was
        mouseClick(field, x(17), 180);
        mouseClick(field, x(21), 180, Qt.LeftButton, Qt.ShiftModifier);
        compare(field.editor.selectedText, " lin");
    }

    function test_fingerBeside() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "border": TextField.Outline,
            "height": 200,
            "text": "first line\nsecond line"
        });
        const touch = touchEvent(field);
        const x = field.inputItem.x + field.editor.positionToRectangle(17).x;
        touch.press(0, field, x, 180).commit();
        verify(!field.activeFocus);
        touch.release(0, field, x, 180).commit();
        verify(field.activeFocus);
        compare(field.editor.cursorPosition, 17);
    }

    function test_readOnly() {
        const stage = createStage(Theme.MacOS);
        const field = createField(stage, {
            "text": "a text",
            "readOnly": true
        });
        verify(field.editor.readOnly);
        field.forceActiveFocus();
        keyClick(Qt.Key_X);
        keyClick(Qt.Key_Tab);
        compare(field.text, "a text");
        field.editor.selectAll();
        verify(field.selectionItem);
    }

    // The mouse's hover over any part of the field, as TextField's
    function test_hover() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "height": 120
        });
        const indicator = field.indicatorItem as Rectangle;
        const s = stage.Theme.colorScheme;
        verify(Qt.colorEqual(indicator.color, s.outline));
        for (const y of [4, 60, 110]) {
            mouseMove(field, 100, y);
            tryVerify(() => Qt.colorEqual(indicator.color, s.onSurface), 2000, "hovered at " + y);
        }
        mouseMove(stage, stage.width - 2, 1);
        tryVerify(() => Qt.colorEqual(indicator.color, s.outline), 2000, "left");
    }

    function test_mirrored() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "labelText": "Label",
            "border": TextField.Outline,
            "prefixIcon": "menu",
            "maxLines": 3,
            "text": "a\nb"
        });
        near(field.inputItem.x, 52, "x");
        field.LayoutMirroring.enabled = true;
        near(field.inputItem.x, 16, "mirrored x");
        near(field.inputItem.width, 212, "mirrored width");
    }

    // A text that an app binds and reads
    function test_textOfAnApp() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "text": "one <b>two</b>\nthree & four"
        });
        compare(field.text, "one <b>two</b>\nthree & four");
        compare(field.length, 27);
        compare(field.editor.lineCount, 2);
        edits.target = field.editor;
        edits.clear();
        field.text = "new";
        compare(field.editor.text, "new");
        compare(edits.count, 0);
        field.forceActiveFocus();
        keyClick(Qt.Key_S);
        compare(field.text, "news");
        compare(edits.count, 1);
    }

    // Another size of the font has another height of the line (textleading.h)
    function test_ownFont() {
        const stage = createStage(Theme.IOS);
        const field = createField(stage, {
            "text": "a\nb"
        });
        field.font.pixelSize = 20;
        compare(field.editor.font.pixelSize, 20);
        compare(field.inputItem.height, 60);
        near(field.editor.positionToRectangle(2).y - field.editor.positionToRectangle(0).y, 30, "line");
        compare(field.text, "a\nb");
    }

    // An app's scroll bar on flickable
    function test_scrollBar() {
        const stage = createStage(Theme.MacOS);
        const field = createTemporaryObject(scrollBarComponent, stage) as MultilineTextField;
        verify(field);
        const bar = field.flickable.T.ScrollBar.vertical;
        verify(bar);
        near(bar.size, 4 / 10, "size");
        field.flickable.contentY = 72;
        near(bar.position, 3 / 10, "position");
    }

    name: "MultilineTextField"
    when: windowShown
    width: 400
    height: 500

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    SignalSpy {
        id: edits

        signalName: "textEdited"
    }

    Component {
        id: stageComponent

        Stage {
            Keys.onEscapePressed: ++escapes.count
        }
    }

    QtObject {
        id: escapes

        property Item target
        property int count
    }

    Component {
        id: fieldComponent

        MultilineTextField {
            x: 20
            y: 20
            width: 280
        }
    }

    Component {
        id: pageComponent

        Flickable {
            width: 320
            height: 100
            contentHeight: 600
            Theme.platform: Theme.Android

            MultilineTextField {
                y: 200
                width: 280
            }
        }
    }

    Component {
        id: lineComponent

        TextField {
            x: 20
            y: 20
            width: 280
        }
    }

    Component {
        id: scrollBarComponent

        MultilineTextField {
            id: field

            width: 280
            maxLines: 4
            text: "1\n2\n3\n4\n5\n6\n7\n8\n9\n10"

            Component.onCompleted: field.flickable.T.ScrollBar.vertical = bar

            T.ScrollBar {
                id: bar
            }
        }
    }
}
