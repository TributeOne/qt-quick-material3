// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtQuick.Window
import QtTest
import Material3
import "../pixels.js" as Pixels

// TextField: the rectangles of its parts against those the reference measured on the
// original (tools/golden/reference/text_field/*.json, tools/golden/SCENES.md "text_field"),
// its colors by state in both themes against the source's defaults and the reference's
// pixels, the heights without a label, the selection it draws itself, the focus by the tab
// key per platform, the mouse's hover, and what assistive technology is told. The touch
// and the moments of the animations are tested in tst_textfieldtouch.qml and
// tst_textfieldmotion.cpp, the outline's pixels in a window in
// tst_textfieldoutlinepixels.cpp: the outline is the module's Outline, a shader, which
// draws nothing offscreen, so here its properties are tested.
//
// The scene is the reference's: 320 x 112 filled with the scheme's surface, the field 280
// wide at x 20, centered in the height. The texts are set in Roboto, the family of the
// reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // A place below which Theme is set, as an app sets it on a window or an item
    component Stage: Rectangle {
        width: 320
        height: 112
        color: Theme.colorScheme.surface
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
    }

    // The widths of texts: what QFont makes of the letter spacing 0.5 of bodyLarge and 0.4
    // of bodySmall leaves them a few hundredths from the reference's
    readonly property real textTolerance: 0.1
    // What a place may differ by: the reference writes three decimals
    readonly property real placeTolerance: 0.001

    // A test that writes the clipboard runs only offscreen, where the clipboard is the process's
    // own (Qt 6.11.3: the offscreen platform keeps the default QPlatformClipboard). In a window
    // it is the system's, the user's.
    function skipUnlessOwnClipboard() {
        if (Qt.platform.pluginName !== "offscreen")
            skip("Writes the clipboard, which is the user's in a window; runs only offscreen.");
    }

    function createStage(platform: int, dark: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        parkPointer(stage);
        return stage;
    }

    // A field as the reference's scene has it: 280 wide, centered in the stage
    function createField(stage: Item, properties: var): TextField {
        const field = createTemporaryObject(fieldComponent, stage, properties) as TextField;
        verify(field);
        return field;
    }

    // Puts the mouse pointer of the test into the stage beside the field. Qt Quick hovers
    // what lies where it last saw a pointer, and before the first event of a test that is
    // where the pointer of the desktop happens to be.
    function parkPointer(stage: Item) {
        mouseMove(stage, stage.width - 2, 1);
    }

    // The Tab key goes to the item: pressed where the system lets it reach every control,
    // and given as the key would give it where the system keeps it to text fields and
    // lists (a setting of macOS)
    function tabTo(item: Item) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            item.forceActiveFocus(Qt.TabFocusReason);
    }

    // The field of a row of the reference in the state of the row
    function fieldOf(stage: Item, row: var): TextField {
        const properties = {
            "labelText": "Label",
            "filled": row.variant === "filled",
            "border": row.variant === "outlined" ? TextField.Outline : TextField.Underline,
            "enabled": row.state !== "disabled"
        };
        if (row.text)
            properties.text = "Input text";
        if (row.helper)
            properties.helperText = "Supporting text";
        if (row.state === "error")
            properties.errorText = "Error text";
        if (row.icons) {
            properties.prefixIcon = "menu";
            properties.suffixIcon = "close";
        }
        const field = createField(stage, properties);
        if (row.state === "focused") {
            field.forceActiveFocus(Qt.TabFocusReason);
            verify(field.activeFocus);
        } else if (row.state === "hovered") {
            mouseMove(field, field.width / 2, field.height / 2);
            // Qt Quick may take a frame to deliver the hover: a second move makes sure the
            // field is hovered before the time of the transitions is counted
            wait(50);
            mouseMove(field, field.width / 2 + 1, field.height / 2);
        }
        // the transitions of the states take 167 ms
        wait(400);
        return field;
    }

    // The rectangle of an item in the stage's coordinates, as the reference lists it
    function rectOf(item: Item, stage: Item): rect {
        return item.mapToItem(stage, Qt.rect(0, 0, item.width, item.height));
    }

    function compareRect(actual: rect, expected: var, widthTolerance: real, what: string) {
        fuzzyCompare(actual.x, expected[0], testCase.placeTolerance, what + " x");
        fuzzyCompare(actual.y, expected[1], testCase.placeTolerance, what + " y");
        fuzzyCompare(actual.width, expected[2], widthTolerance, what + " width");
        fuzzyCompare(actual.height, expected[3], testCase.placeTolerance, what + " height");
    }

    // A text part: its rectangle and, as the fifth number, its baseline in the stage
    function compareText(part: Item, stage: Item, expected: var, what: string) {
        verify(part, what);
        const actual = rectOf(part, stage);
        compareRect(actual, expected, testCase.textTolerance, what);
        fuzzyCompare(actual.y + part.baselineOffset, expected[4], testCase.placeTolerance, what + " baseline");
    }

    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
    }

    // Color.alphaBlend of an opaque background (flutter: dart:ui painting.dart:468-500)
    function blend(foreground: color, background: color): color {
        const a = foreground.a;
        return Qt.rgba(a * foreground.r + (1 - a) * background.r, a * foreground.g + (1 - a) * background.g, a * foreground.b + (1 - a) * background.b, 1);
    }

    // Whether two colors are the same to the 8 bits per channel a picture keeps
    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(sameColor(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    // A pixel of the stage against a color the reference measured, "#rrggbb"
    function comparePixel(image: var, item: Item, x: real, y: real, expected: string, what: string) {
        const actual = Pixels.at(image, item, x, y);
        verify(sameColor(actual, expected), what + ": " + actual + " at " + x + ", " + y + ", expected " + expected);
    }

    // The Text that draws a text part: the part itself, or the line in the scaled box of
    // the label
    function textOf(part: Item): Text {
        return part instanceof Text ? part as Text : part.children[0] as Text;
    }

    // The Outline in the container
    function outlineOf(field: TextField): Outline {
        const children = field.background.children;
        for (let i = 0; i < children.length; ++i) {
            if (children[i] instanceof Outline)
                return children[i] as Outline;
        }
        return null;
    }

    // The cursor delegate the field made
    function cursorOf(field: TextField): TextFieldCursor {
        for (let i = 0; i < field.children.length; ++i) {
            const child = field.children[i];
            if (child instanceof TextFieldCursor)
                return child as TextFieldCursor;
        }
        return null;
    }

    // Whether a cursor is painted, whatever the time of its blink: not cursorVisible, which only
    // says that the input wants one. The input makes its delegate when it first wants a cursor, with
    // the focus (Qt 6.11.3: qquicktextinput.cpp:805-812): one without a delegate has not had it yet
    function cursorPainted(field: TextField): bool {
        const cursor = cursorOf(field);
        verify(cursor || !field.activeFocus && !field.cursorVisible, "a field with the focus has a cursor delegate");
        return cursor !== null && cursor.caretItem.visible;
    }

    function test_robotoIsLoaded() {
        compare(regular.status, FontLoader.Ready);
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {
            "labelText": "Label"
        });
        compare(textOf(field.labelItem).fontInfo.family, "Roboto");
        compare(field.font.family, "Roboto");
        // bodyLarge (generated/text_field_defaults_m3.g.dart:18,
        // generated/typography_defaults_m3.g.dart:132-141)
        compare(field.font.pixelSize, 16);
    }

    // The supporting text: its place, height and baseline as the reference has them, its
    // width Qt's own advance of the text in its font. Qt keeps the advances of the glyphs
    // and the letter spacing in 64ths of a pixel and cuts the rest off; at the 12 px of
    // bodySmall with its spacing 0.4 that makes "Supporting text" 87.406 wide against the
    // reference's 87.697 (0.150 from the advances, 0.141 from the spacing, 25/64 for 0.4)
    // and "Error text" 52.656 against 52.844. Listed in docs/known-differences.md.
    function compareSupporting(part: Item, stage: Item, expected: var) {
        verify(part, "supporting");
        const line = part as Text;
        const actual = rectOf(part, stage);
        fuzzyCompare(actual.x, expected[0], testCase.placeTolerance, "supporting x");
        fuzzyCompare(actual.y, expected[1], testCase.placeTolerance, "supporting y");
        fuzzyCompare(actual.height, expected[3], testCase.placeTolerance, "supporting height");
        // The place of the glyphs is computed from the line in whole pixels, 16, where
        // the source takes 12 x 1.33 = 15.96: the baseline is lower by half the difference
        // (src/material3/typography/textstyle.h, docs/known-differences.md)
        const style = stage.Theme.textTheme.bodySmall;
        const shift = (style.pixelLineHeight - style.fontSize * style.lineHeight) / 2;
        fuzzyCompare(shift, 0.02, 1e-9, "shift of the baseline");
        fuzzyCompare(actual.y + part.baselineOffset, expected[4] + shift, testCase.placeTolerance, "supporting baseline");
        metrics.font = line.font;
        metrics.text = line.text;
        compare(actual.width, metrics.advanceWidth, "supporting width");
    }

    // The selection of the whole text: from the top of the letters to the bottom of the
    // line as the reference has it, and from the first glyph to the end of the last
    // where Qt draws them. The reference's box begins 0.25 further right and is 72.023
    // wide (Qt: 71.953): the original's text engine puts half of the letter spacing (0.5
    // for bodyLarge) before each glyph, Qt puts all of it after the glyph (engine
    // behaviour, not read). The highlight stays with the glyphs Qt draws.
    function compareSelection(field: TextField, stage: Item, expected: var) {
        verify(field.selectionItem, "selection");
        const actual = rectOf(field.selectionItem, stage);
        const start = field.positionToRectangle(0).x;
        const end = field.positionToRectangle(field.length).x;
        fuzzyCompare(actual.x, field.x + field.leftPadding + start, testCase.placeTolerance, "selection x");
        fuzzyCompare(actual.x, expected[0] - 0.25, testCase.placeTolerance, "selection x against the reference");
        fuzzyCompare(actual.width, end - start, testCase.placeTolerance, "selection width");
        fuzzyCompare(actual.y, expected[1], testCase.placeTolerance, "selection y");
        fuzzyCompare(actual.height, expected[3], testCase.placeTolerance, "selection height");
    }

    // Every measure file of the reference: tools/golden/reference/text_field/<tag>.json.
    // The parts a file does not list are null.
    function test_geometry_data(): list<var> {
        return [
            {
                "tag": "filled.disabled.ios.dark",
                "variant": "filled",
                "state": "disabled",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled.disabled.ios.light",
                "variant": "filled",
                "state": "disabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled.disabled.macos.dark",
                "variant": "filled",
                "state": "disabled",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled.disabled.macos.light",
                "variant": "filled",
                "state": "disabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled.enabled.ios.dark",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled.enabled.ios.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled.enabled.macos.dark",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled.enabled.macos.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled.error.ios.dark",
                "variant": "filled",
                "state": "error",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 42, 248, 24, 59.469],
                "supporting": [36, 78, 52.844, 16, 90.082],
                "indicator": [20, 73, 280, 1]
            },
            {
                "tag": "filled.error.ios.light",
                "variant": "filled",
                "state": "error",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 42, 248, 24, 59.469],
                "supporting": [36, 78, 52.844, 16, 90.082],
                "indicator": [20, 73, 280, 1]
            },
            {
                "tag": "filled.error.macos.dark",
                "variant": "filled",
                "state": "error",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 42, 248, 24, 59.469],
                "supporting": [36, 74, 52.844, 16, 86.082],
                "indicator": [20, 69, 280, 1]
            },
            {
                "tag": "filled.error.macos.light",
                "variant": "filled",
                "state": "error",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 42, 248, 24, 59.469],
                "supporting": [36, 74, 52.844, 16, 86.082],
                "indicator": [20, 69, 280, 1]
            },
            {
                "tag": "filled.focused.ios.dark",
                "variant": "filled",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 82, 280, 2]
            },
            {
                "tag": "filled.focused.ios.light",
                "variant": "filled",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 82, 280, 2]
            },
            {
                "tag": "filled.focused.macos.dark",
                "variant": "filled",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 78, 280, 2]
            },
            {
                "tag": "filled.focused.macos.light",
                "variant": "filled",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 78, 280, 2]
            },
            {
                "tag": "filled.hovered.ios.dark",
                "variant": "filled",
                "state": "hovered",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled.hovered.ios.light",
                "variant": "filled",
                "state": "hovered",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled.hovered.macos.dark",
                "variant": "filled",
                "state": "hovered",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled.hovered.macos.light",
                "variant": "filled",
                "state": "hovered",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled_helper.enabled.ios.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": true,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 42, 248, 24, 59.469],
                "supporting": [36, 78, 87.697, 16, 90.082],
                "indicator": [20, 73, 280, 1]
            },
            {
                "tag": "filled_helper.enabled.macos.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": true,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 42, 248, 24, 59.469],
                "supporting": [36, 74, 87.697, 16, 86.082],
                "indicator": [20, 69, 280, 1]
            },
            {
                "tag": "filled_icons.enabled.ios.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": true,
                "container": [20, 28, 280, 56],
                "label": [72, 48, 41.148, 16, 61.469],
                "input": [72, 52, 176, 24, 69.469],
                "prefixIcon": [32, 44, 24, 24],
                "suffixIcon": [264, 44, 24, 24],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled_icons.enabled.macos.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": true,
                "container": [20, 32, 280, 48],
                "label": [64, 48, 41.148, 16, 61.469],
                "input": [64, 52, 192, 24, 69.469],
                "prefixIcon": [28, 44, 24, 24],
                "suffixIcon": [268, 44, 24, 24],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled_text.enabled.ios.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "filled_text.enabled.macos.light",
                "variant": "filled",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "filled_text.focused.ios.light",
                "variant": "filled",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "indicator": [20, 82, 280, 2]
            },
            {
                "tag": "filled_text.focused.macos.light",
                "variant": "filled",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 36, 30.861, 12, 46.102],
                "input": [36, 52, 248, 24, 69.469],
                "selection": [36.25, 54.625, 72.023, 21.375],
                "indicator": [20, 78, 280, 2]
            },
            {
                "tag": "outlined.disabled.ios.dark",
                "variant": "outlined",
                "state": "disabled",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.disabled.ios.light",
                "variant": "outlined",
                "state": "disabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.disabled.macos.dark",
                "variant": "outlined",
                "state": "disabled",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined.disabled.macos.light",
                "variant": "outlined",
                "state": "disabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined.enabled.ios.dark",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.enabled.ios.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.enabled.macos.dark",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined.enabled.macos.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined.error.ios.dark",
                "variant": "outlined",
                "state": "error",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 34, 248, 24, 51.469],
                "supporting": [36, 78, 52.844, 16, 90.082],
                "indicator": [20, 18, 280, 56]
            },
            {
                "tag": "outlined.error.ios.light",
                "variant": "outlined",
                "state": "error",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 34, 248, 24, 51.469],
                "supporting": [36, 78, 52.844, 16, 90.082],
                "indicator": [20, 18, 280, 56]
            },
            {
                "tag": "outlined.error.macos.dark",
                "variant": "outlined",
                "state": "error",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 34, 248, 24, 51.469],
                "supporting": [36, 74, 52.844, 16, 86.082],
                "indicator": [20, 22, 280, 48]
            },
            {
                "tag": "outlined.error.macos.light",
                "variant": "outlined",
                "state": "error",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 34, 248, 24, 51.469],
                "supporting": [36, 74, 52.844, 16, 86.082],
                "indicator": [20, 22, 280, 48]
            },
            {
                "tag": "outlined.focused.ios.dark",
                "variant": "outlined",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 23, 30.861, 12, 33.102],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.focused.ios.light",
                "variant": "outlined",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 23, 30.861, 12, 33.102],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.focused.macos.dark",
                "variant": "outlined",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 27, 30.861, 12, 37.102],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined.focused.macos.light",
                "variant": "outlined",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 27, 30.861, 12, 37.102],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined.hovered.ios.dark",
                "variant": "outlined",
                "state": "hovered",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.hovered.ios.light",
                "variant": "outlined",
                "state": "hovered",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined.hovered.macos.dark",
                "variant": "outlined",
                "state": "hovered",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined.hovered.macos.light",
                "variant": "outlined",
                "state": "hovered",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 48, 41.148, 16, 61.469],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined_helper.enabled.ios.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": true,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 34, 248, 24, 51.469],
                "supporting": [36, 78, 87.697, 16, 90.082],
                "indicator": [20, 18, 280, 56]
            },
            {
                "tag": "outlined_helper.enabled.macos.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": true,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [36, 38, 41.148, 16, 51.469],
                "input": [36, 34, 248, 24, 51.469],
                "supporting": [36, 74, 87.697, 16, 86.082],
                "indicator": [20, 22, 280, 48]
            },
            {
                "tag": "outlined_icons.enabled.ios.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": true,
                "container": [20, 28, 280, 56],
                "label": [72, 48, 41.148, 16, 61.469],
                "input": [72, 44, 176, 24, 61.469],
                "prefixIcon": [32, 44, 24, 24],
                "suffixIcon": [264, 44, 24, 24],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined_icons.enabled.macos.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": true,
                "container": [20, 32, 280, 48],
                "label": [64, 48, 41.148, 16, 61.469],
                "input": [64, 44, 192, 24, 61.469],
                "prefixIcon": [28, 44, 24, 24],
                "suffixIcon": [268, 44, 24, 24],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined_text.enabled.ios.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 22.5, 30.861, 12, 32.602],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined_text.enabled.macos.light",
                "variant": "outlined",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 26.5, 30.861, 12, 36.602],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "outlined_text.focused.ios.light",
                "variant": "outlined",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [36, 23, 30.861, 12, 33.102],
                "input": [36, 44, 248, 24, 61.469],
                "indicator": [20, 28, 280, 56]
            },
            {
                "tag": "outlined_text.focused.macos.light",
                "variant": "outlined",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [36, 27, 30.861, 12, 37.102],
                "input": [36, 44, 248, 24, 61.469],
                "selection": [36.25, 46.625, 72.023, 21.375],
                "indicator": [20, 32, 280, 48]
            },
            {
                "tag": "plain.disabled.ios.dark",
                "variant": "plain",
                "state": "disabled",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain.disabled.ios.light",
                "variant": "plain",
                "state": "disabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain.disabled.macos.dark",
                "variant": "plain",
                "state": "disabled",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain.disabled.macos.light",
                "variant": "plain",
                "state": "disabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain.enabled.ios.dark",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain.enabled.ios.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain.enabled.macos.dark",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain.enabled.macos.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain.error.ios.dark",
                "variant": "plain",
                "state": "error",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [20, 38, 41.148, 16, 51.469],
                "input": [20, 42, 280, 24, 59.469],
                "supporting": [20, 78, 52.844, 16, 90.082],
                "indicator": [20, 73, 280, 1]
            },
            {
                "tag": "plain.error.ios.light",
                "variant": "plain",
                "state": "error",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [20, 38, 41.148, 16, 51.469],
                "input": [20, 42, 280, 24, 59.469],
                "supporting": [20, 78, 52.844, 16, 90.082],
                "indicator": [20, 73, 280, 1]
            },
            {
                "tag": "plain.error.macos.dark",
                "variant": "plain",
                "state": "error",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [20, 38, 41.148, 16, 51.469],
                "input": [20, 42, 280, 24, 59.469],
                "supporting": [20, 74, 52.844, 16, 86.082],
                "indicator": [20, 69, 280, 1]
            },
            {
                "tag": "plain.error.macos.light",
                "variant": "plain",
                "state": "error",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [20, 38, 41.148, 16, 51.469],
                "input": [20, 42, 280, 24, 59.469],
                "supporting": [20, 74, 52.844, 16, 86.082],
                "indicator": [20, 69, 280, 1]
            },
            {
                "tag": "plain.focused.ios.dark",
                "variant": "plain",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 82, 280, 2]
            },
            {
                "tag": "plain.focused.ios.light",
                "variant": "plain",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 82, 280, 2]
            },
            {
                "tag": "plain.focused.macos.dark",
                "variant": "plain",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 78, 280, 2]
            },
            {
                "tag": "plain.focused.macos.light",
                "variant": "plain",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 78, 280, 2]
            },
            {
                "tag": "plain.hovered.ios.dark",
                "variant": "plain",
                "state": "hovered",
                "platform": Theme.IOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain.hovered.ios.light",
                "variant": "plain",
                "state": "hovered",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain.hovered.macos.dark",
                "variant": "plain",
                "state": "hovered",
                "platform": Theme.MacOS,
                "dark": true,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain.hovered.macos.light",
                "variant": "plain",
                "state": "hovered",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 48, 41.148, 16, 61.469],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain_helper.enabled.ios.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": true,
                "icons": false,
                "container": [20, 18, 280, 56],
                "label": [20, 38, 41.148, 16, 51.469],
                "input": [20, 42, 280, 24, 59.469],
                "supporting": [20, 78, 87.697, 16, 90.082],
                "indicator": [20, 73, 280, 1]
            },
            {
                "tag": "plain_helper.enabled.macos.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": true,
                "icons": false,
                "container": [20, 22, 280, 48],
                "label": [20, 38, 41.148, 16, 51.469],
                "input": [20, 42, 280, 24, 59.469],
                "supporting": [20, 74, 87.697, 16, 86.082],
                "indicator": [20, 69, 280, 1]
            },
            {
                "tag": "plain_icons.enabled.ios.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": true,
                "container": [20, 28, 280, 56],
                "label": [72, 48, 41.148, 16, 61.469],
                "input": [72, 52, 176, 24, 69.469],
                "prefixIcon": [32, 44, 24, 24],
                "suffixIcon": [264, 44, 24, 24],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain_icons.enabled.macos.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": false,
                "helper": false,
                "icons": true,
                "container": [20, 32, 280, 48],
                "label": [64, 48, 41.148, 16, 61.469],
                "input": [64, 52, 192, 24, 69.469],
                "prefixIcon": [28, 44, 24, 24],
                "suffixIcon": [268, 44, 24, 24],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain_text.enabled.ios.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.IOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 83, 280, 1]
            },
            {
                "tag": "plain_text.enabled.macos.light",
                "variant": "plain",
                "state": "enabled",
                "platform": Theme.MacOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 79, 280, 1]
            },
            {
                "tag": "plain_text.focused.ios.light",
                "variant": "plain",
                "state": "focused",
                "platform": Theme.IOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 28, 280, 56],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "indicator": [20, 82, 280, 2]
            },
            {
                "tag": "plain_text.focused.macos.light",
                "variant": "plain",
                "state": "focused",
                "platform": Theme.MacOS,
                "dark": false,
                "text": true,
                "helper": false,
                "icons": false,
                "container": [20, 32, 280, 48],
                "label": [20, 36, 30.861, 12, 46.102],
                "input": [20, 52, 280, 24, 69.469],
                "selection": [20.25, 54.625, 72.023, 21.375],
                "indicator": [20, 78, 280, 2]
            }
        ];
    }

    function test_geometry(row: var) {
        const stage = createStage(row.platform, row.dark);
        const field = fieldOf(stage, row);
        compareRect(rectOf(field.background, stage), row.container, testCase.placeTolerance, "container");
        compareText(field.labelItem, stage, row.label, "label");
        compareText(field.inputItem, stage, row.input, "input");
        // the field's own baseline is the input's
        fuzzyCompare(field.y + field.baselineOffset, row.input[4], testCase.placeTolerance, "baselineOffset");
        compareRect(rectOf(field.indicatorItem, stage), row.indicator, testCase.placeTolerance, "indicator");
        if (row.supporting !== undefined)
            compareSupporting(field.supportingItem, stage, row.supporting);
        else
            compare(field.supportingItem, null, "supporting");
        if (row.prefixIcon !== undefined) {
            compareRect(rectOf(field.prefixIconItem, stage), row.prefixIcon, testCase.placeTolerance, "prefix icon");
            compareRect(rectOf(field.suffixIconItem, stage), row.suffixIcon, testCase.placeTolerance, "suffix icon");
        } else {
            compare(field.prefixIconItem, null, "prefix icon");
            compare(field.suffixIconItem, null, "suffix icon");
        }
        if (row.selection !== undefined)
            compareSelection(field, stage, row.selection);
        else {
            compare(field.selectionItem, null, "selection");
        }
    }

    // The colors of the states, by the source's rules: the border side
    // (generated/input_decorator_defaults_m3.g.dart:45-89, input_decorator.dart:2312-2325),
    // the fill (:38-41, input_decorator.dart:139, :2184-2189, theme_data.dart:564), the
    // label (:117-162), the input (generated/text_field_defaults_m3.g.dart:10-16), the
    // supporting text (:165-177), the suffix icon (:103-114) and the cursor
    // (text_field.dart:1235-1238, app.dart:966-967)
    function test_colors_data(): list<var> {
        const rows = [];
        for (const variant of ["plain", "filled", "outlined"]) {
            for (const state of ["enabled", "hovered", "focused", "disabled", "error"]) {
                for (const dark of [false, true])
                    rows.push({
                        "tag": variant + "." + state + (dark ? ".dark" : ".light"),
                        "variant": variant,
                        "state": state,
                        "dark": dark
                    });
            }
        }
        return rows;
    }

    function test_colors(row: var) {
        const stage = createStage(Theme.IOS, row.dark);
        const field = fieldOf(stage, {
            "variant": row.variant,
            "state": row.state,
            "icons": true,
            "helper": row.state !== "error"
        });
        const s = stage.Theme.colorScheme;
        const filled = row.variant === "filled";
        let border = filled ? s.onSurfaceVariant : s.outline;
        let label = s.onSurfaceVariant;
        let input = s.onSurface;
        let supporting = s.onSurfaceVariant;
        let suffix = s.onSurfaceVariant;
        let fill = filled ? s.surfaceContainerHighest : Qt.rgba(0, 0, 0, 0);
        let width = 1;
        if (row.state === "disabled") {
            border = withOpacity(s.onSurface, filled ? 0.38 : 0.12);
            label = input = supporting = suffix = withOpacity(s.onSurface, 0.38);
            fill = filled ? withOpacity(s.onSurface, 0.04) : fill;
        } else if (row.state === "error") {
            border = label = supporting = suffix = s.error;
        } else if (row.state === "focused") {
            border = label = s.primary;
            width = 2;
        } else if (row.state === "hovered") {
            border = s.onSurface;
            if (filled)
                fill = blend(withOpacity(row.dark ? "white" : "black", 0.04), fill);
        }
        compareColor((field.background as Rectangle).color, fill, "fill");
        compareColor(textOf(field.labelItem).color, label, "label");
        compareColor(field.color, input, "input");
        compareColor(textOf(field.supportingItem).color, supporting, "supporting");
        compareColor((field.suffixIconItem as Icon).color, suffix, "suffix icon");
        compareColor((field.prefixIconItem as Icon).color, row.state === "disabled" ? withOpacity(s.onSurface, 0.38) : s.onSurfaceVariant, "prefix icon");
        // the border as it is drawn: a pixel of the underline in the middle of the
        // container's lower edge, or of the outline in the middle of its left side
        const image = grabImage(stage);
        const container = rectOf(field.background, stage);
        const under = fill.a > 0 ? blend(fill, stage.color) : stage.color;
        const shown = blend(border, under);
        const outline = outlineOf(field);
        verify(outline, "outline");
        if (row.variant === "outlined") {
            verify(outline.visible);
            compareColor(outline.color, border, "outline");
            compare(outline.strokeWidth, width, "outline width");
            compare(outline.radius, 4); // input_border.dart:333
            comparePixel(image, stage, container.x + width + 0.5, container.y + container.height / 2, under.toString(), "inside the outline");
        } else {
            verify(!outline.visible);
            comparePixel(image, stage, container.x + 140, container.y + container.height - 0.5, shown.toString(), "underline");
            comparePixel(image, stage, container.x + 140, container.y + container.height - width + 0.5, shown.toString(), "underline, upper pixel");
            comparePixel(image, stage, container.x + 140, container.y + container.height - width - 0.5, under.toString(), "above the underline");
        }
        if (row.state === "focused") {
            const cursor = cursorOf(field);
            verify(cursor, "cursor");
            compareColor((cursor.caretItem as Rectangle).color, s.primary, "cursor");
        }
    }

    // The pixels the reference measured (tools/golden/SCENES.md "text_field", the table of
    // hovered; plain.*, filled.* and outlined.*.ios.<theme>.png): the indicator and the
    // inside of the container, enabled and hovered
    function test_measuredPixels_data(): list<var> {
        return [
            {
                "tag": "plain.enabled.light",
                "variant": "plain",
                "state": "enabled",
                "dark": false,
                "indicator": "#79747e",
                "inside": "#fef7ff"
            },
            {
                "tag": "plain.enabled.dark",
                "variant": "plain",
                "state": "enabled",
                "dark": true,
                "indicator": "#938f99",
                "inside": "#141218"
            },
            {
                "tag": "plain.hovered.light",
                "variant": "plain",
                "state": "hovered",
                "dark": false,
                "indicator": "#1d1b20",
                "inside": "#fef7ff"
            },
            {
                "tag": "plain.hovered.dark",
                "variant": "plain",
                "state": "hovered",
                "dark": true,
                "indicator": "#e6e0e9",
                "inside": "#141218"
            },
            {
                "tag": "outlined.enabled.light",
                "variant": "outlined",
                "state": "enabled",
                "dark": false,
                "indicator": "#79747e",
                "inside": "#fef7ff"
            },
            {
                "tag": "outlined.hovered.dark",
                "variant": "outlined",
                "state": "hovered",
                "dark": true,
                "indicator": "#e6e0e9",
                "inside": "#141218"
            },
            {
                "tag": "filled.enabled.light",
                "variant": "filled",
                "state": "enabled",
                "dark": false,
                "indicator": "#49454f",
                "inside": "#e6e0e9"
            },
            {
                "tag": "filled.enabled.dark",
                "variant": "filled",
                "state": "enabled",
                "dark": true,
                "indicator": "#cac4d0",
                "inside": "#36343b"
            },
            {
                "tag": "filled.hovered.light",
                "variant": "filled",
                "state": "hovered",
                "dark": false,
                "indicator": "#1d1b20",
                "inside": "#ddd7e0"
            },
            {
                "tag": "filled.hovered.dark",
                "variant": "filled",
                "state": "hovered",
                "dark": true,
                "indicator": "#e6e0e9",
                "inside": "#3e3c43"
            }
        ];
    }

    function test_measuredPixels(row: var) {
        const stage = createStage(Theme.IOS, row.dark);
        const field = fieldOf(stage, row);
        const image = grabImage(stage);
        const container = rectOf(field.background, stage);
        if (row.variant === "outlined")
            compareColor(outlineOf(field).color, row.indicator, "outline");
        else
            comparePixel(image, stage, container.x + 140, container.y + container.height - 0.5, row.indicator, "underline");
        // right of the label, above the input
        comparePixel(image, stage, container.x + 200, container.y + 6, row.inside, "inside");
    }

    // The outline's gap at the floated label: from 4 before the label's scaled box to 4
    // after it (input_border.dart:334, :561-565, input_decorator.dart:1624), in the
    // container's coordinates from its left edge, also when mirrored; no gap while the
    // label rests, and none without a label
    function test_outlineGap_data(): list<var> {
        return [
            {
                "tag": "focused, ios",
                "platform": Theme.IOS,
                "mirrored": false,
                "text": "",
                "focused": true
            },
            {
                "tag": "with text, macos",
                "platform": Theme.MacOS,
                "mirrored": false,
                "text": "Input text",
                "focused": false
            },
            {
                "tag": "focused, mirrored",
                "platform": Theme.IOS,
                "mirrored": true,
                "text": "",
                "focused": true
            },
            {
                "tag": "with an icon, focused",
                "platform": Theme.IOS,
                "mirrored": false,
                "text": "",
                "focused": true,
                "icon": true
            }
        ];
    }

    function test_outlineGap(row: var) {
        const stage = createStage(row.platform, false);
        const field = createField(stage, {
            "labelText": "Label",
            "border": TextField.Outline,
            "prefixIcon": row.icon ? "menu" : ""
        });
        field.LayoutMirroring.enabled = row.mirrored;
        const outline = outlineOf(field);
        verify(outline);
        compare(outline.gapExtent, 0, "resting");
        if (row.focused)
            field.forceActiveFocus(Qt.TabFocusReason);
        else
            field.text = row.text;
        wait(400);
        const label = rectOf(field.labelItem, field.background);
        fuzzyCompare(outline.gapStart, label.x - 4, testCase.placeTolerance, "gap start");
        fuzzyCompare(outline.gapExtent, label.width + 8, testCase.placeTolerance, "gap extent");
        // in an outlined field the floated label moves over the icon to the content
        // padding (input_decorator.dart:1679-1681)
        if (!row.mirrored)
            fuzzyCompare(label.x, 16, testCase.placeTolerance, "label x");
        else
            fuzzyCompare(label.x + label.width, field.width - 16, testCase.placeTolerance, "label end");
        // the outline is the container
        compare(rectOf(outline, field.background), Qt.rect(0, 0, field.background.width, field.background.height));
        field.labelText = "";
        compare(outline.gapExtent, 0, "no label");
    }

    // In a mirrored layout the text ends 3 before the hint: the width of the cursor and 1, which
    // the source keeps free at the right (flutter: rendering/editable.dart:25, :1279, :2279)
    function test_mirroredTextEndsBeforeTheCursorsRoom() {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {
            "placeholderText": "x"
        });
        field.LayoutMirroring.enabled = true;
        const hint = findHint(field);
        field.text = "Text";
        fuzzyCompare(hint.x + hint.width, field.width, testCase.placeTolerance, "hint");
        fuzzyCompare(field.leftPadding + field.positionToRectangle(4).x, field.width - 3, 0.5, "text");
    }

    // Heights by the source's layout (input_decorator.dart:1126-1149, :2661-2696): a filled
    // or plain field without a label is 48 high on both platforms, through the minimum;
    // an outlined one has no room for a floated label to give up; an icon makes the
    // container at least as high as its slot (input_decorator.dart:2517-2525), and the
    // line stays at the top padding, since the content is then as high as the minimum
    // and nothing centers it (input_decorator.dart:1147-1149, :1164-1170, :1198-1200)
    function test_heights_data(): list<var> {
        return [
            {
                "tag": "plain without label, ios",
                "platform": Theme.IOS,
                "properties": {},
                "height": 48,
                "inputY": 12
            },
            {
                "tag": "plain without label, macos",
                "platform": Theme.MacOS,
                "properties": {},
                "height": 48,
                "inputY": 12
            },
            {
                "tag": "filled without label, ios",
                "platform": Theme.IOS,
                "properties": {
                    "filled": true
                },
                "height": 48,
                "inputY": 12
            },
            {
                "tag": "filled without label, macos",
                "platform": Theme.MacOS,
                "properties": {
                    "filled": true
                },
                "height": 48,
                "inputY": 12
            },
            {
                "tag": "outlined without label, ios",
                "platform": Theme.IOS,
                "properties": {
                    "border": TextField.Outline
                },
                "height": 56,
                "inputY": 16
            },
            {
                "tag": "outlined without label, macos",
                "platform": Theme.MacOS,
                "properties": {
                    "border": TextField.Outline
                },
                "height": 48,
                "inputY": 12
            },
            {
                "tag": "plain with label, android",
                "platform": Theme.Android,
                "properties": {
                    "labelText": "Label"
                },
                "height": 56,
                "inputY": 24
            },
            {
                "tag": "plain with label, linux",
                "platform": Theme.Linux,
                "properties": {
                    "labelText": "Label"
                },
                "height": 48,
                "inputY": 20
            },
            {
                "tag": "plain with an icon, no label, ios",
                "platform": Theme.IOS,
                "properties": {
                    "prefixIcon": "menu"
                },
                "height": 48,
                "inputY": 8
            }
        ];
    }

    function test_heights(row: var) {
        const stage = createStage(row.platform, false);
        const field = createField(stage, row.properties);
        compare(field.implicitHeight, row.height);
        compare(field.background.height, row.height);
        fuzzyCompare(field.inputItem.y, row.inputY, testCase.placeTolerance, "input y");
        compare(field.inputItem.height, 24);
    }

    // The room for the floated label of a field with an underline is the text scale times
    // 4 + 0.75 of the label's font size (input_decorator.dart:2661-2664); the input's line
    // grows with bodyLarge
    function test_heightsAtTextScale_data(): list<var> {
        return [
            {
                "tag": "2",
                "scale": 2,
                // 2 * (4 + 12) + 8 + 48 + 8
                "height": 96,
                "inputY": 40,
                "line": 48
            },
            {
                "tag": "1.5",
                "scale": 1.5,
                // 1.5 * (4 + 12) + 8 + 36 + 8
                "height": 76,
                "inputY": 32,
                "line": 36
            },
            {
                "tag": "1",
                "scale": 1,
                "height": 56,
                "inputY": 24,
                "line": 24
            }
        ];
    }

    function test_heightsAtTextScale(row: var) {
        const stage = createStage(Theme.Android, false);
        stage.Theme.textScale = row.scale;
        const field = createField(stage, {
            "labelText": "Label"
        });
        compare(field.implicitHeight, row.height);
        fuzzyCompare(field.inputItem.y, row.inputY, testCase.placeTolerance, "input y");
        compare(field.inputItem.height, row.line);
    }

    // A field without anything set: the source's default decoration, an underline without
    // a fill (input_decorator.dart:2300-2302, :3014), 48 high, and no width of its own
    // beyond the paddings, which are 0 for it (input_decorator.dart:2679-2684)
    function test_bare() {
        const stage = createStage(Theme.MacOS, false);
        const field = createTemporaryObject(bareComponent, stage) as TextField;
        verify(field);
        compare(field.border, TextField.Underline);
        verify(!field.filled);
        compare(field.implicitHeight, 48);
        compare(field.implicitWidth, 0);
        compare(field.leftPadding, 0);
        compare(field.rightPadding, 0);
        compare(field.labelItem, null);
        compare(field.supportingItem, null);
        compare(field.prefixIconItem, null);
        compare(field.suffixIconItem, null);
        compare(field.selectionItem, null);
        verify(field.indicatorItem);
        verify(field.indicatorItem !== field.background);
        compare(field.indicatorItem.height, 1);
        compare((field.background as Rectangle).color.a, 0);
        compare(field.cursorWidth, 2); // text_field.dart:312
        compare(field.cursorColor, stage.Theme.colorScheme.primary);
        compare(field.fillColor, stage.Theme.colorScheme.surfaceContainerHighest);
    }

    // The hint (placeholderText) is as wide as the field would like to be; it lies where
    // the input is (input_decorator.dart:1572-1574) and goes when there is text
    function test_placeholder() {
        const stage = createStage(Theme.MacOS, false);
        const field = createTemporaryObject(hintComponent, stage) as TextField;
        verify(field);
        metrics.font = field.font;
        metrics.text = "x";
        fuzzyCompare(field.implicitWidth, metrics.advanceWidth, testCase.placeTolerance, "implicit width");
        compare(field.implicitHeight, 48);
        compare(field.placeholderTextColor, stage.Theme.colorScheme.onSurfaceVariant);
        const hint = findHint(field);
        verify(hint, "hint");
        verify(hint.visible);
        compare(hint.y, field.inputItem.y);
        compare(hint.height, 24);
        fuzzyCompare(hint.baselineOffset + hint.y, field.baselineOffset, testCase.placeTolerance, "hint on the input's baseline");
        field.text = "a";
        tryCompare(hint, "visible", false);
        // a field with paddings and a filled decoration
        field.filled = true;
        fuzzyCompare(field.implicitWidth, Math.max(field.contentWidth, metrics.advanceWidth) + 32, testCase.placeTolerance, "filled implicit width");
    }

    // The Text that shows the placeholder: the one whose text it is
    function findHint(item: Item): Text {
        for (let i = 0; i < item.children.length; ++i) {
            const child = item.children[i];
            if (child instanceof Text && (child as Text).text === "x")
                return child as Text;
            const inner = findHint(child);
            if (inner)
                return inner;
        }
        return null;
    }

    // The enumerators of the border, written as an app writes them
    function test_border() {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {
            "border": TextField.Outline
        });
        compare(field.indicatorItem, field.background);
        field.border = TextField.Underline;
        verify(field.indicatorItem !== field.background);
    }

    // Parts come and go with what they show
    function test_partsFollowTheContent() {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {});
        compare(field.labelItem, null);
        field.labelText = "Label";
        verify(field.labelItem);
        compare(field.supportingItem, null);
        field.helperText = "Help";
        compare(textOf(field.supportingItem).text, "Help");
        field.errorText = "Wrong";
        compare(textOf(field.supportingItem).text, "Wrong");
        field.errorText = "";
        compare(textOf(field.supportingItem).text, "Help");
        field.helperText = "";
        compare(field.supportingItem, null);
        field.prefixIcon = "menu";
        verify(field.prefixIconItem);
        compare(field.suffixIconItem, null);
        field.suffixIcon = "close";
        verify(field.suffixIconItem);
        compare(field.prefixIconItem.width, 24);
        compare(field.suffixIconItem.height, 24);
    }

    // The selection the field draws itself, against the reference's three captures of a
    // whole selection (*_text.focused.macos.light.json, test_geometry) and here what it
    // does with a part of the text, a text that is scrolled and a password
    function test_selectionOfAPart() {
        const stage = createStage(Theme.MacOS, false);
        const field = createField(stage, {
            "labelText": "Label",
            "filled": true,
            "text": "Input text"
        });
        field.forceActiveFocus();
        field.select(2, 5);
        const box = rectOf(field.selectionItem, field);
        fuzzyCompare(box.x, field.leftPadding + field.positionToRectangle(2).x, testCase.placeTolerance, "start");
        fuzzyCompare(box.width, field.positionToRectangle(5).x - field.positionToRectangle(2).x, testCase.placeTolerance, "width");
        // from the top of the letters to the bottom of the line
        fuzzyCompare(box.y, field.inputItem.y + 2.625, testCase.placeTolerance, "top");
        fuzzyCompare(box.height, 21.375, testCase.placeTolerance, "height");
        // the template draws none of its own, and the selected text keeps its color
        compare(field.selectionColor.a, 0);
        compare(field.selectedTextColor, field.color);
        compareColor((field.selectionItem as Rectangle).color, withOpacity(stage.Theme.colorScheme.primary, 0.4), "color");
        // without the focus it is not drawn (text_field.dart:1750-1751)
        field.focus = false;
        stage.forceActiveFocus();
        compare(field.selectionItem, null);
    }

    function test_selectionOfAScrolledText() {
        const stage = createStage(Theme.MacOS, false);
        const field = createField(stage, {
            "labelText": "Label",
            "filled": true,
            "text": "A text far longer than the field it is written in, so that it scrolls"
        });
        field.forceActiveFocus();
        field.cursorPosition = field.length;
        field.select(0, field.length);
        const input = rectOf(field.inputItem, field);
        const box = rectOf(field.selectionItem, field);
        // it ends with the input on both sides
        fuzzyCompare(box.x, input.x, testCase.placeTolerance, "start");
        fuzzyCompare(box.x + box.width, input.x + input.width, testCase.placeTolerance, "end");
        // a part that is scrolled out of view on the left
        field.select(2, field.length - 3);
        const part = rectOf(field.selectionItem, field);
        fuzzyCompare(part.x, input.x, testCase.placeTolerance, "start of a part");
        fuzzyCompare(part.x + part.width, field.leftPadding + field.positionToRectangle(field.length - 3).x, testCase.placeTolerance, "end of a part");
        verify(part.x + part.width < input.x + input.width);
    }

    function test_selectionOfAPassword() {
        const stage = createStage(Theme.MacOS, false);
        const field = createField(stage, {
            "labelText": "Label",
            "echoMode": TextInput.Password,
            "text": "secret"
        });
        field.forceActiveFocus();
        field.selectAll();
        const box = rectOf(field.selectionItem, field);
        fuzzyCompare(box.x, field.leftPadding + field.positionToRectangle(0).x, testCase.placeTolerance, "start");
        fuzzyCompare(box.width, field.positionToRectangle(6).x - field.positionToRectangle(0).x, testCase.placeTolerance, "width");
        verify(box.width > 0);
    }

    // Focus by the tab key with text in the field: the whole text is selected on the
    // desktop platforms, the cursor stays at the end on the others (flutter 3.41.7:
    // packages/flutter/lib/src/widgets/editable_text.dart:2106-2119, :4776-4794)
    function test_tabFocus_data(): list<var> {
        return [
            {
                "tag": "ios",
                "platform": Theme.IOS,
                "selects": false
            },
            {
                "tag": "android",
                "platform": Theme.Android,
                "selects": false
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS,
                "selects": true
            },
            {
                "tag": "linux",
                "platform": Theme.Linux,
                "selects": true
            },
            {
                "tag": "windows",
                "platform": Theme.Windows,
                "selects": true
            }
        ];
    }

    function test_tabFocus(row: var) {
        const stage = createStage(row.platform, false);
        const first = createField(stage, {
            "labelText": "First"
        });
        const second = createField(stage, {
            "labelText": "Second",
            "text": "Input text"
        });
        first.forceActiveFocus();
        tabTo(second);
        verify(second.activeFocus);
        if (row.selects) {
            compare(second.selectedText, "Input text");
        } else {
            compare(second.selectedText, "");
            compare(second.cursorPosition, second.length);
        }
        // a focus an app gives selects nothing
        first.forceActiveFocus();
        second.deselect();
        second.forceActiveFocus();
        compare(second.selectedText, "");
    }

    // The key as tabTo() gives it, in either direction
    function stepTo(item: Item, backwards: bool) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(backwards ? Qt.Key_Backtab : Qt.Key_Tab, backwards ? Qt.ShiftModifier : Qt.NoModifier);
        else
            item.forceActiveFocus(backwards ? Qt.BacktabFocusReason : Qt.TabFocusReason);
    }

    // Shift+Tab selects all as Tab does, on macOS, Linux and Windows, also over an old selection and in a
    // read-only field;
    // elsewhere the old selection stays (flutter 3.47.9: widgets/editable_text.dart:4961-4980,
    // :2116-2128)
    function test_keysSelect_data(): list<var> {
        const rows = [];
        const platforms = {
            "ios": Theme.IOS,
            "android": Theme.Android,
            "macos": Theme.MacOS,
            "linux": Theme.Linux,
            "windows": Theme.Windows
        };
        for (const name of Object.keys(platforms)) {
            for (const backwards of [false, true]) {
                for (const variant of ["", "old selection", "read only"]) {
                    rows.push({
                        "tag": name + (backwards ? " Shift+Tab" : " Tab") + (variant === "" ? "" : ", " + variant),
                        "platform": platforms[name],
                        "backwards": backwards,
                        "variant": variant,
                        "selects": name !== "ios" && name !== "android"
                    });
                }
            }
        }
        return rows;
    }

    function test_keysSelect(row: var) {
        const stage = createStage(row.platform, false);
        const texts = {
            "text": "Input text"
        };
        const first = createField(stage, texts);
        const second = createField(stage, texts);
        const from = row.backwards ? second : first;
        const to = row.backwards ? first : second;
        to.readOnly = row.variant === "read only";
        from.forceActiveFocus();
        verify(!to.activeFocus);
        if (row.variant === "old selection")
            to.select(1, 3);
        stepTo(to, row.backwards);
        verify(to.activeFocus);
        compare(to.focusReason, row.backwards ? Qt.BacktabFocusReason : Qt.TabFocusReason);
        if (row.selects)
            compare(to.selectedText, "Input text");
        else
            compare(to.selectedText, row.variant === "old selection" ? "np" : "");
    }

    // Which focus selects the whole text, by selectAllOnFocus and the platform (flutter 3.47.9:
    // widgets/editable_text.dart:2116-2128, :4246-4252, :4963-4970). A press never does: the
    // cursor is where the press is, a finger's on iOS at the end of its word (widgets/
    // text_selection.dart:2510-2533, :2632-2667, :2711).
    function test_selectAllOnFocus_data(): list<var> {
        const rows = [];
        const platforms = {
            "ios": Theme.IOS,
            "android": Theme.Android,
            "macos": Theme.MacOS,
            "linux": Theme.Linux,
            "windows": Theme.Windows
        };
        for (const name of Object.keys(platforms)) {
            const desktop = name !== "ios" && name !== "android";
            for (const value of [undefined, true, false]) {
                for (const way of ["Tab", "Shift+Tab", "the app", "focus", "click", "tap"]) {
                    if (way === "tap" && (desktop || value === false))
                        continue;
                    const pressed = way === "click" || way === "tap";
                    rows.push({
                        "tag": name + ", " + (value ?? "not set") + ", " + way,
                        "platform": platforms[name],
                        "value": value,
                        "way": way,
                        "selects": value === undefined ? desktop && way.endsWith("Tab") : value && !pressed,
                        "cursor": !pressed ? -1 : way === "tap" && name === "ios" ? 5 : 3
                    });
                }
            }
        }
        return rows;
    }

    function test_selectAllOnFocus(row: var) {
        const stage = createStage(row.platform, false);
        const texts = {
            "text": "Input text"
        };
        const first = createField(stage, texts);
        const second = createField(stage, texts);
        const backwards = row.way === "Shift+Tab";
        const from = backwards ? second : first;
        const to = backwards ? first : second;
        compare(to.selectAllOnFocus, undefined);
        to.selectAllOnFocus = row.value;
        from.forceActiveFocus();
        verify(!to.activeFocus);
        const x = to.inputItem.x + to.positionToRectangle(3).x + 1;
        const y = to.inputItem.y + to.inputItem.height / 2;
        if (row.way.endsWith("Tab")) {
            stepTo(to, backwards);
        } else if (row.way === "the app") {
            to.forceActiveFocus();
        } else if (row.way === "focus") {
            to.focus = true;
        } else if (row.way === "click") {
            mouseClick(to, x, y);
        } else {
            stage.Theme.selectionControls = Theme.StyleControls;
            // no double tap with the row before
            wait(Application.styleHints.mouseDoubleClickInterval + 50);
            const touch = touchEvent(to);
            touch.press(0, to, x, y).commit();
            touch.release(0, to, x, y).commit();
            wait(0);
        }
        verify(to.activeFocus);
        compare(to.selectedText, row.selects ? "Input text" : "");
        if (row.cursor >= 0)
            compare(to.cursorPosition, row.cursor);
    }

    // The field with the focus in a window that opens: the focus comes with the window, and the
    // cursor stays where it is, as with the original's autofocus (flutter 3.47.9:
    // widgets/editable_text.dart:3364-3371)
    function test_windowOpensWithTheFocus() {
        if (Qt.platform.pluginName !== "offscreen")
            skip("Takes the focus from the desktop's active window; runs only offscreen.");
        const window = createTemporaryObject(focusedWindowComponent, testCase) as Window;
        verify(window);
        const field = window.contentItem.children[0] as TextField;
        window.requestActivate();
        tryCompare(field, "activeFocus", true);
        compare(field.focusReason, Qt.ActiveWindowFocusReason);
        compare(field.selectedText, "");
        testCase.Window.window.requestActivate();
        tryCompare(testCase.Window.window, "active", true);
    }

    // A popup that closes gives the focus back, which is a focus like another one
    function test_popupGivesTheFocusBack_data(): list<var> {
        return [
            {
                "tag": "not set",
                "value": undefined,
                "selected": ""
            },
            {
                "tag": "true",
                "value": true,
                "selected": "Input text"
            }
        ];
    }

    function test_popupGivesTheFocusBack(row: var) {
        const stage = createStage(Theme.MacOS, false);
        const field = createField(stage, {
            "text": "Input text",
            "selectAllOnFocus": row.value
        });
        field.forceActiveFocus();
        const popup = createTemporaryObject(popupComponent, stage) as T.Popup;
        verify(popup);
        popup.open();
        tryCompare(popup, "opened", true);
        verify(!field.activeFocus);
        field.cursorPosition = 1;
        popup.close();
        tryCompare(field, "activeFocus", true);
        compare(field.selectedText, row.selected);
    }

    // The focus that comes back with the window leaves the cursor where it was, also where the
    // tab key brought it first (flutter 3.47.9: widgets/editable_text.dart:4961-4980, not where the
    // app is just resumed)
    function test_windowComesBack_data(): list<var> {
        return [
            {
                "tag": "not set",
                "value": undefined
            },
            {
                "tag": "selectAllOnFocus",
                "value": true
            }
        ];
    }

    function test_windowComesBack(row: var) {
        const window = testCase.Window.window;
        if (Qt.platform.pluginName !== "offscreen")
            skip("Takes the focus from the desktop's active window; runs only offscreen.");
        const stage = createStage(Theme.MacOS, false);
        const field = createField(stage, {
            "text": "Input text",
            "selectAllOnFocus": row.value
        });
        window.requestActivate();
        tryCompare(window, "active", true);
        field.forceActiveFocus(Qt.TabFocusReason);
        compare(field.selectedText, "Input text");
        field.cursorPosition = 1;
        compare(field.selectedText, "");
        const other = createTemporaryObject(otherWindowComponent, testCase) as Window;
        verify(other);
        other.requestActivate();
        tryCompare(other, "active", true);
        tryCompare(field, "activeFocus", false);
        verify(!cursorPainted(field));
        window.requestActivate();
        tryCompare(window, "active", true);
        tryCompare(field, "activeFocus", true);
        compare(field.focusReason, Qt.ActiveWindowFocusReason);
        compare(field.selectedText, "");
        compare(field.cursorPosition, 1);
        verify(cursorPainted(field));
    }

    // A cursor is painted only with the focus: in tools/compare a cursor that the original does
    // not have is no difference
    function test_noCursorWithoutFocus_data(): list<var> {
        return [
            {
                "tag": "ios",
                "platform": Theme.IOS
            },
            {
                "tag": "android",
                "platform": Theme.Android
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS
            }
        ];
    }

    function test_noCursorWithoutFocus(row: var) {
        const stage = createStage(row.platform, false);
        for (const text of ["", "Input text"]) {
            const field = createField(stage, {
                "text": text
            });
            verify(!cursorPainted(field), "before");
            field.forceActiveFocus();
            verify(cursorPainted(field), "with the focus");
            field.focus = false;
            verify(!field.activeFocus);
            verify(!cursorPainted(field), "after");
            field.destroy();
        }
    }

    // The cursor of an empty focused field: 2 wide (text_field.dart:312); on iOS and macOS
    // 2 higher than the line, with round ends, beginning where the input begins (measured
    // in plain.focused.<platform>.light.png: x input.x, y input.y - 1, 2 x 26); elsewhere
    // as high as the line, with square ends (flutter 3.41.7:
    // packages/flutter/lib/src/rendering/editable.dart:2323-2335)
    function test_cursorGeometry_data(): list<var> {
        return [
            {
                "tag": "ios",
                "platform": Theme.IOS,
                "top": -1,
                "height": 26,
                "radius": 2
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS,
                "top": -1,
                "height": 26,
                "radius": 2
            },
            {
                "tag": "android",
                "platform": Theme.Android,
                "top": 0,
                "height": 24,
                "radius": 0
            }
        ];
    }

    function test_cursorGeometry(row: var) {
        const stage = createStage(row.platform, false);
        const field = createField(stage, {
            "labelText": "Label"
        });
        field.forceActiveFocus(Qt.TabFocusReason);
        const cursor = cursorOf(field);
        verify(cursor);
        const caret = cursor.caretItem as Rectangle;
        verify(caret.visible);
        const box = rectOf(caret, stage);
        const input = rectOf(field.inputItem, stage);
        fuzzyCompare(box.x, input.x, testCase.placeTolerance, "x");
        fuzzyCompare(box.y, input.y + row.top, testCase.placeTolerance, "y");
        compare(box.width, 2);
        compare(box.height, row.height);
        compare(caret.radius, row.radius);
        // an error colors it (text_field.dart:1235-1238)
        field.errorText = "Wrong";
        compareColor(caret.color, stage.Theme.colorScheme.error, "error color");
    }

    // cursorHeight and inputLineHeight, 0: not set. The cursor is in the middle of the line, on
    // iOS and macOS 2 higher (flutter 3.47.9: rendering/editable.dart:1835-1862, :2323-2335); the
    // line's height is the field's too, with the letters in its middle.
    function test_cursorAndLineHeight_data(): list<var> {
        const rows = [];
        const platforms = {
            "ios": Theme.IOS,
            "android": Theme.Android,
            "macos": Theme.MacOS,
            "linux": Theme.Linux,
            "windows": Theme.Windows
        };
        for (const name of Object.keys(platforms)) {
            for (const [cursor, line] of [[0, 0], [12, 0], [40, 0], [0, 40], [12, 40]]) {
                rows.push({
                    "tag": name + ", cursor " + cursor + ", line " + line,
                    "platform": platforms[name],
                    "cursor": cursor,
                    "line": line,
                    "above": name === "ios" || name === "macos" ? 1 : 0
                });
            }
        }
        return rows;
    }

    function test_cursorAndLineHeight(row: var) {
        const stage = createStage(row.platform, false);
        const field = createField(stage, {
            "labelText": "Label"
        });
        const height = field.implicitHeight;
        const line = row.line > 0 ? row.line : 24;
        const cursor = row.cursor > 0 ? row.cursor : line;
        if (row.line > 0)
            field.inputLineHeight = row.line;
        if (row.cursor > 0)
            field.cursorHeight = row.cursor;
        field.forceActiveFocus();
        const caret = cursorOf(field).caretItem;
        verify(caret.visible);
        const box = rectOf(caret, field);
        compare(field.implicitHeight, height + line - 24);
        compare(field.inputItem.height, line);
        lineMetrics.font = field.font;
        compareLine(field, "letters");
        fuzzyCompare(box.y, field.inputItem.y + (line - cursor) / 2 - row.above, testCase.placeTolerance, "y");
        compare(box.height, cursor + 2 * row.above);
    }

    // How far a page scrolls for the cursor
    function scrolledFor(cursorHeight: real): real {
        const page = createTemporaryObject(pageComponent, testCase.parent) as Flickable;
        verify(page);
        const field = page.contentItem.children[0] as TextField;
        field.cursorHeight = cursorHeight;
        field.forceActiveFocus();
        wait(300);
        verify(page.contentY > 0);
        return page.contentY;
    }

    // The page scrolls for the cursor as high as it is: by half of 40 - 24 more
    function test_cursorHeightInView() {
        fuzzyCompare(testCase.scrolledFor(40) - testCase.scrolledFor(24), 8, 0.5);
    }

    // The text stays on its line, whatever comes into the field and however: Qt's text input
    // scrolls its text up as soon as its line is higher than the box between the top and
    // the bottom padding, and the cursor goes up with it, under the floated label. The source
    // places the input by its baseline (input_decorator.dart:1163-1170, :1533, :1570),
    // which does not move with the text. Checked in both borders, with and without a helper
    // text, for text typed and pasted with and without the focus, a text longer than the
    // field and a line higher than the font's (a script the font has no glyphs for, drawn
    // in a taller fallback font).
    function test_textStaysOnItsLine_data(): list<var> {
        return [
            {
                "tag": "underline",
                "border": TextField.Underline,
                "filled": false,
                "helper": false
            },
            {
                "tag": "underline, filled, helper",
                "border": TextField.Underline,
                "filled": true,
                "helper": true
            },
            {
                "tag": "outline",
                "border": TextField.Outline,
                "filled": false,
                "helper": false
            },
            {
                "tag": "outline, helper",
                "border": TextField.Outline,
                "filled": false,
                "helper": true
            }
        ];
    }

    // The line of the field's text: its top where the letters begin, and the box of the
    // template's text holds the whole line, so that it has nothing to scroll
    function compareLine(field: TextField, what: string) {
        const lineTop = field.inputItem.y + (field.inputItem.height - (lineMetrics.ascent + lineMetrics.descent)) / 2;
        fuzzyCompare(field.topPadding, lineTop, testCase.placeTolerance, what + ": top padding");
        fuzzyCompare(field.cursorRectangle.y, lineTop, testCase.placeTolerance, what + ": cursor rectangle");
        fuzzyCompare(field.positionToRectangle(0).y, 0, testCase.placeTolerance, what + ": not scrolled");
        const box = field.height - field.topPadding - field.bottomPadding;
        verify(field.contentHeight <= box, what + ": a line " + field.contentHeight + " high in a box " + box + " high");
    }

    // The cursor of a focused field on its line, and below the floated label
    function compareCaret(field: TextField, stage: Item, what: string) {
        const cursor = cursorOf(field);
        verify(cursor, what);
        const caret = cursor.caretItem as Rectangle;
        verify(caret.visible, what + ": caret shown");
        const box = rectOf(caret, field);
        // iOS: 1 above the line and 2 higher than it (test_cursorGeometry)
        fuzzyCompare(box.y, field.inputItem.y - 1, testCase.placeTolerance, what + ": caret y");
        compare(box.height, field.inputItem.height + 2, what + ": caret height");
        const label = rectOf(field.labelItem, field);
        verify(label.y + label.height <= box.y, what + ": label ends at " + (label.y + label.height) + ", caret begins at " + box.y);
    }

    function test_textStaysOnItsLine(row: var) {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {
            "labelText": "Node id",
            "border": row.border,
            "filled": row.filled,
            "helperText": row.helper ? "Help" : ""
        });
        lineMetrics.font = field.font;
        compareLine(field, "empty");
        const longText = "https://node.example.com:8443/a/path/far/longer/than/the/field/is/wide";
        // a text the field gets while it has no focus, as an app sets it
        field.insert(0, longText);
        compareLine(field, "set without the focus");
        wait(400);
        compareLine(field, "set without the focus, label floated");
        field.clear();
        wait(400);
        // typed with the focus
        field.forceActiveFocus(Qt.TabFocusReason);
        wait(400);
        compareCaret(field, stage, "focused");
        field.insert(0, "node_ABCDEFGHJK12");
        compareLine(field, "typed");
        compareCaret(field, stage, "typed");
        // pasted with the focus: a long text, then one in a script Roboto has no glyphs for; in
        // a window the test ends here
        testCase.skipUnlessOwnClipboard();
        const source = createField(stage, {
            "text": longText
        });
        source.selectAll();
        source.copy();
        field.clear();
        field.paste();
        compare(field.text, longText);
        compareLine(field, "pasted");
        compareCaret(field, stage, "pasted");
        source.text = "नमस्ते ไทย";
        source.selectAll();
        source.copy();
        field.paste();
        compareLine(field, "pasted, a higher line");
        compareCaret(field, stage, "pasted, a higher line");
        // pasted without the focus
        stage.forceActiveFocus();
        field.clear();
        wait(400);
        field.paste();
        compareLine(field, "pasted without the focus");
    }

    // A mouse over the field hovers it, and only while it is there
    function test_mouseHovers() {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {
            "labelText": "Label"
        });
        const image = () => grabImage(stage);
        const container = rectOf(field.background, stage);
        const s = stage.Theme.colorScheme;
        const underline = () => Pixels.at(image(), stage, container.x + 140, container.y + container.height - 1);
        verify(sameColor(underline(), s.outline));
        mouseMove(field, 100, 20);
        tryVerify(() => sameColor(underline(), s.onSurface), 1000, "hovered");
        parkPointer(stage);
        tryVerify(() => sameColor(underline(), s.outline), 1000, "left");
        // a disabled field shows no hover (input_decorator.dart:2112)
        field.enabled = false;
        mouseMove(field, 100, 20);
        wait(300);
        verify(sameColor(underline(), blend(withOpacity(s.onSurface, 0.12), stage.color)));
    }

    // The text before the input (input_decorator.dart:1022-1028, :1563-1567, :2468-2477): on
    // the input's line and baseline, in its font and the hint's color; the input begins behind
    // it, with and without it showing, and the label where it would without it
    function test_prefixText_data(): list<var> {
        return [
            {
                "tag": "underline",
                "properties": {},
                "start": 0,
                "floated": 0
            },
            {
                "tag": "filled",
                "properties": {
                    "filled": true
                },
                "start": 16,
                "floated": 16
            },
            {
                "tag": "outline, icon",
                "properties": {
                    "border": TextField.Outline,
                    "prefixIcon": "menu"
                },
                "start": 52,
                "floated": 16
            }
        ];
    }

    function test_prefixText(row: var) {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, Object.assign({
            "labelText": "Label",
            "prefixText": "@ab"
        }, row.properties));
        metrics.font = field.font;
        metrics.text = "@ab";
        const prefix = field.prefixItem as Text;
        verify(prefix);
        fuzzyCompare(prefix.width, metrics.advanceWidth, testCase.textTolerance, "width");
        // at rest it does not show, and nothing but the input stands elsewhere
        compare(prefix.opacity, 0);
        fuzzyCompare(field.labelItem.x, row.start, testCase.placeTolerance, "label at rest");
        fuzzyCompare(field.leftPadding, row.start + prefix.width, testCase.placeTolerance, "left padding");
        const height = field.implicitHeight;
        field.forceActiveFocus();
        tryCompare(prefix, "opacity", 1);
        wait(200);
        fuzzyCompare(prefix.x, row.start, testCase.placeTolerance, "x");
        fuzzyCompare(field.inputItem.x, row.start + prefix.width, testCase.placeTolerance, "input x");
        fuzzyCompare(field.labelItem.x, row.floated, testCase.placeTolerance, "floated label");
        compare(prefix.y, field.inputItem.y);
        compare(prefix.height, 24);
        fuzzyCompare(prefix.y + prefix.baselineOffset, field.baselineOffset, testCase.placeTolerance, "baseline");
        compare(prefix.font, field.font);
        compare(prefix.color, stage.Theme.colorScheme.onSurfaceVariant);
        compare(field.implicitHeight, height);
        field.placeholderTextColor = "red";
        compare(prefix.color, "#ff0000");
        // it is no part of the text, and a text keeps it there
        field.text = "x";
        compare(field.length, 1);
        stage.forceActiveFocus();
        wait(250);
        compare(prefix.opacity, 1);
        field.text = "";
        tryCompare(prefix, "opacity", 0);
        // another text, and none
        field.prefixText = "@";
        metrics.text = "@";
        fuzzyCompare(field.leftPadding, row.start + metrics.advanceWidth, testCase.textTolerance, "shorter");
        field.prefixText = "";
        compare(field.prefixItem, null);
        compare(field.leftPadding, row.start);
        field.prefixText = "@ab";
        verify(field.prefixItem);
        fuzzyCompare(field.leftPadding, row.start + field.prefixItem.width, testCase.placeTolerance, "there again");
    }

    // Without a label the hint stands where the input begins, and the text before the input
    // shows with the focus only, also here (input_decorator.dart:2011, :2470, :1883)
    function test_prefixTextAndHint() {
        const stage = createStage(Theme.MacOS, false);
        const field = createField(stage, {
            "placeholderText": "x",
            "prefixText": "@"
        });
        const hint = findHint(field);
        verify(hint.visible);
        compare(field.prefixItem.opacity, 0);
        fuzzyCompare(hint.x, field.prefixItem.width, testCase.placeTolerance, "hint x");
        field.forceActiveFocus();
        tryCompare(field.prefixItem, "opacity", 1);
        verify(hint.visible);
    }

    function test_prefixTextMirrored() {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {
            "labelText": "Label",
            "filled": true,
            "prefixText": "@ab"
        });
        field.LayoutMirroring.enabled = true;
        field.forceActiveFocus();
        wait(300);
        const prefix = field.prefixItem;
        fuzzyCompare(prefix.x + prefix.width, 264, testCase.placeTolerance, "at the right");
        fuzzyCompare(field.inputItem.x + field.inputItem.width, 264 - prefix.width, testCase.placeTolerance, "input's end");
        fuzzyCompare(field.labelItem.x + field.labelItem.width, 264, testCase.placeTolerance, "label's end");
        compare(field.leftPadding, 16);
    }

    // One element for assistive technology: the label is its name, the error text, else
    // the helper text its description (the hint, tst_textfieldaccessible.cpp); an app's
    // own values win
    function test_accessibility() {
        const stage = createStage(Theme.IOS, false);
        const field = createField(stage, {
            "labelText": "Name",
            "placeholderText": "Jane"
        });
        compare(field.Accessible.name, "Name");
        compare(field.Accessible.description, "");
        field.helperText = "As others see it";
        compare(field.Accessible.description, "As others see it");
        field.errorText = "Too short";
        compare(field.Accessible.description, "Too short");
        field.errorText = "";
        compare(field.Accessible.description, "As others see it");
        // the texts inside are not elements of their own
        verify(textOf(field.labelItem).Accessible.ignored);
        verify(textOf(field.supportingItem).Accessible.ignored);
        const own = createTemporaryObject(ownAccessibleComponent, stage) as TextField;
        verify(own);
        compare(own.Accessible.name, "Own name");
        compare(own.Accessible.description, "Own description");
    }

    name: "TextField"
    when: windowShown
    width: 400
    height: 300

    FontLoader {
        id: regular

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    TextMetrics {
        id: metrics
    }

    FontMetrics {
        id: lineMetrics
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: fieldComponent

        TextField {
            x: 20
            y: (112 - height) / 2
            width: 280
        }
    }

    Component {
        id: otherWindowComponent

        Window {
            width: 100
            height: 100
            visible: true
        }
    }

    Component {
        id: focusedWindowComponent

        Window {
            width: 320
            height: 100
            visible: true

            TextField {
                focus: true
                selectAllOnFocus: true
                text: "Input text"
            }
        }
    }

    Component {
        id: popupComponent

        T.Popup {
            focus: true
            contentItem: Item {
                focus: true
            }
        }
    }

    Component {
        id: pageComponent

        Flickable {
            width: 320
            height: 100
            contentHeight: 600
            Theme.platform: Theme.Android

            TextField {
                y: 200
                width: 280
            }
        }
    }

    Component {
        id: bareComponent

        TextField {}
    }

    Component {
        id: hintComponent

        TextField {
            placeholderText: "x"
        }
    }

    Component {
        id: ownAccessibleComponent

        TextField {
            labelText: "Label"
            helperText: "Helper"
            Accessible.name: "Own name"
            Accessible.description: "Own description"
        }
    }
}
