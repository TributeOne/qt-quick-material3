// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// The buttons TextButton, FilledButton, OutlinedButton, ElevatedButton and IconButton. Their
// sizes per platform against the measures of the reference (tools/golden/reference, in logical
// pixels, written here relative to the button), their colors per state against the
// source's generated defaults, the overrides, the toggle of the icon button, the hover of
// a mouse and not of a finger, keyboard and accessibility.
//
// The label is set in Roboto, the family of the reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. The state is watched from the start of each test; a
    // test that presses calls skipIfActivationLost() after the press, before what it
    // asserts about it. Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    // A place below which Theme is set, as an app sets it on a window or an item
    component Stage: Item {
        width: 380
        height: 280
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
    }

    // What QFont makes of the letter spacing 0.1 of labelLarge leaves the width of
    // "Label" a few hundredths below the reference's 34.618
    readonly property real textTolerance: 0.1

    function createStage(platform: int, dark: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        return stage;
    }

    function createButton(kind: string, stage: Item, properties: var): var {
        const components = {
            "text": textComponent,
            "filled": filledComponent,
            "tonal": tonalComponent,
            "outlined": outlinedComponent,
            "elevated": elevatedComponent,
            "icon": iconComponent
        };
        // the name of the icon is part of a group and cannot be an initial property
        const initial = {};
        for (const name in properties) {
            if (name !== "iconName")
                initial[name] = properties[name];
        }
        const button = createTemporaryObject(components[kind], stage, initial);
        verify(button, kind);
        if (properties.iconName !== undefined)
            button.icon.name = properties.iconName;
        return button;
    }

    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, opacity);
    }

    // Whether two colors are the same to the 8 bits per channel a Text keeps of its color
    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    // A container without an outline to see has none (ButtonContainer.qml)
    function outlineShown(container: ButtonContainer): color {
        return container.outline !== null ? container.outline.color : "#00000000";
    }

    // A color that is on its way for 200 ms
    function tryColor(read: var, expected: color, what: string) {
        tryVerify(() => sameColor(read(), expected), 2000);
        verify(sameColor(read(), expected), what + ": " + read() + ", expected " + expected);
    }

    // The box of a part in the button's coordinates
    function box(button: Item, part: Item): rect {
        return part.mapToItem(button, Qt.rect(0, 0, part.width, part.height));
    }

    function compareBox(actual: rect, x: real, y: real, width: real, height: real, what: string) {
        fuzzyCompare(actual.x, x, textTolerance, what + " x");
        fuzzyCompare(actual.y, y, 0.001, what + " y");
        fuzzyCompare(actual.width, width, textTolerance, what + " width");
        fuzzyCompare(actual.height, height, 0.001, what + " height");
    }

    function test_robotoIsLoaded() {
        compare(regular.status, FontLoader.Ready);
        compare(medium.status, FontLoader.Ready);
        const stage = createStage(Theme.IOS, false);
        const button = createButton("text", stage, {});
        compare((button.labelItem as Text).fontInfo.family, "Roboto");
        // labelLarge (generated/typography_defaults_m3.g.dart:102-107)
        compare((button.labelItem as Text).font.pixelSize, 14);
        compare((button.labelItem as Text).font.weight, Font.Medium);
    }

    // tools/golden/reference/<component>/label.enabled.<platform>.light.json and
    // icon.enabled.<platform>.light.json: container, label, icon, tap_target, moved so
    // that the tap target begins at 0, 0
    function test_labelButtonSizes_data(): list<var> {
        return [
            {
                "tag": "text, ios",
                "kind": "text",
                "platform": Theme.IOS,
                "icon": false,
                "tap": [64, 48],
                "container": [0, 4, 64, 40],
                "label": [14.691, 14]
            },
            {
                "tag": "text, macos",
                "kind": "text",
                "platform": Theme.MacOS,
                "icon": false,
                "tap": [58.618, 32],
                "container": [0, 0, 58.618, 32],
                "label": [12, 6]
            },
            {
                "tag": "text with icon, ios",
                "kind": "text",
                "platform": Theme.IOS,
                "icon": true,
                "tap": [88.618, 48],
                "container": [0, 4, 88.618, 40],
                "label": [38, 14],
                "iconBox": [12, 15]
            },
            {
                "tag": "text with icon, macos",
                "kind": "text",
                "platform": Theme.MacOS,
                "icon": true,
                "tap": [88.618, 32],
                "container": [0, 0, 88.618, 32],
                "label": [38, 6],
                "iconBox": [12, 7]
            },
            {
                "tag": "filled, ios",
                "kind": "filled",
                "platform": Theme.IOS,
                "icon": false,
                "tap": [82.618, 48],
                "container": [0, 4, 82.618, 40],
                "label": [24, 14]
            },
            {
                "tag": "filled, macos",
                "kind": "filled",
                "platform": Theme.MacOS,
                "icon": false,
                "tap": [82.618, 32],
                "container": [0, 0, 82.618, 32],
                "label": [24, 6]
            },
            {
                "tag": "filled with icon, ios",
                "kind": "filled",
                "platform": Theme.IOS,
                "icon": true,
                "tap": [100.618, 48],
                "container": [0, 4, 100.618, 40],
                "label": [42, 14],
                "iconBox": [16, 15]
            },
            {
                "tag": "filled with icon, macos",
                "kind": "filled",
                "platform": Theme.MacOS,
                "icon": true,
                "tap": [100.618, 32],
                "container": [0, 0, 100.618, 32],
                "label": [42, 6],
                "iconBox": [16, 7]
            },
            {
                "tag": "tonal, ios",
                "kind": "tonal",
                "platform": Theme.IOS,
                "icon": false,
                "tap": [82.618, 48],
                "container": [0, 4, 82.618, 40],
                "label": [24, 14]
            },
            {
                "tag": "tonal with icon, macos",
                "kind": "tonal",
                "platform": Theme.MacOS,
                "icon": true,
                "tap": [100.618, 32],
                "container": [0, 0, 100.618, 32],
                "label": [42, 6],
                "iconBox": [16, 7]
            },
            {
                "tag": "outlined, ios",
                "kind": "outlined",
                "platform": Theme.IOS,
                "icon": false,
                "tap": [82.618, 48],
                "container": [0, 4, 82.618, 40],
                "label": [24, 14]
            },
            {
                "tag": "outlined, macos",
                "kind": "outlined",
                "platform": Theme.MacOS,
                "icon": false,
                "tap": [82.618, 32],
                "container": [0, 0, 82.618, 32],
                "label": [24, 6]
            },
            {
                "tag": "outlined with icon, ios",
                "kind": "outlined",
                "platform": Theme.IOS,
                "icon": true,
                "tap": [100.618, 48],
                "container": [0, 4, 100.618, 40],
                "label": [42, 14],
                "iconBox": [16, 15]
            },
            {
                "tag": "outlined with icon, macos",
                "kind": "outlined",
                "platform": Theme.MacOS,
                "icon": true,
                "tap": [100.618, 32],
                "container": [0, 0, 100.618, 32],
                "label": [42, 6],
                "iconBox": [16, 7]
            },
            {
                "tag": "elevated, ios",
                "kind": "elevated",
                "platform": Theme.IOS,
                "icon": false,
                "tap": [82.618, 48],
                "container": [0, 4, 82.618, 40],
                "label": [24, 14]
            },
            {
                "tag": "elevated, macos",
                "kind": "elevated",
                "platform": Theme.MacOS,
                "icon": false,
                "tap": [82.618, 32],
                "container": [0, 0, 82.618, 32],
                "label": [24, 6]
            },
            {
                "tag": "elevated with icon, ios",
                "kind": "elevated",
                "platform": Theme.IOS,
                "icon": true,
                "tap": [100.618, 48],
                "container": [0, 4, 100.618, 40],
                "label": [42, 14],
                "iconBox": [16, 15]
            },
            {
                "tag": "elevated with icon, macos",
                "kind": "elevated",
                "platform": Theme.MacOS,
                "icon": true,
                "tap": [100.618, 32],
                "container": [0, 0, 100.618, 32],
                "label": [42, 6],
                "iconBox": [16, 7]
            }
        ];
    }

    function test_labelButtonSizes(data) {
        const stage = createStage(data.platform, false);
        const button = createButton(data.kind, stage, data.icon ? {
            "iconName": "add"
        } : {});
        fuzzyCompare(button.width, data.tap[0], textTolerance, "tap target width");
        compare(button.height, data.tap[1]);
        compareBox(box(button, button.background), data.container[0], data.container[1], data.container[2], data.container[3], "container");
        // the insets are what makes the container smaller than the tap target
        compare(button.topInset, data.container[1]);
        compare(button.bottomInset, data.container[1]);
        compare(button.leftInset, 0);
        compare(button.rightInset, 0);

        // the line of the label: 34.618 x 20 (labelLarge, 14 * 1.43 rounded)
        verify(button.labelItem);
        compareBox(box(button, button.labelItem), data.label[0], data.label[1], 34.618, 20, "label");
        compare((button.labelItem as Text).text, "Label");
        // the baseline of the reference lies 14.795 below the top of the line
        fuzzyCompare(button.labelItem.baselineOffset, 14.795, 0.25);

        if (data.icon) {
            verify(button.iconItem);
            compareBox(box(button, button.iconItem), data.iconBox[0], data.iconBox[1], 18, 18, "icon");
            compare((button.iconItem as Icon).name, "add");
        } else {
            compare(button.iconItem, null);
        }
        // the content item is the room inside the paddings
        compare(button.contentItem.width, button.availableWidth);
        compare(button.contentItem.height, button.availableHeight);
    }

    // IconAlignment.end of a kind of button (button_style_button.dart:61-67)
    function iconAlignmentEnd(kind: string): int {
        return kind === "text" ? TextButton.End : kind === "outlined" ? OutlinedButton.End : kind === "elevated" ? ElevatedButton.End : FilledButton.End;
    }

    // tools/golden/reference/<component>/icon_end.enabled.<platform>.light.json, moved as
    // above. [start, end] are the paddings with an icon, which the alignment leaves
    // (text_button.dart:536, filled_button.dart:594, outlined_button.dart:513); y is the
    // top of the container and of the label's line.
    function test_labelButtonIconAlignment_data(): list<var> {
        const rows = [];
        const kinds = [["text", 12, 16, 88.618], ["filled", 16, 24, 100.618], ["tonal", 16, 24, 100.618], ["outlined", 16, 24, 100.618], ["elevated", 16, 24, 100.618]];
        for (const kind of kinds) {
            rows.push({
                "tag": kind[0] + ", ios",
                "kind": kind[0],
                "platform": Theme.IOS,
                "start": kind[1],
                "end": kind[2],
                "width": kind[3],
                "container": [4, 40],
                "labelY": 14
            });
            rows.push({
                "tag": kind[0] + ", macos",
                "kind": kind[0],
                "platform": Theme.MacOS,
                "start": kind[1],
                "end": kind[2],
                "width": kind[3],
                "container": [0, 32],
                "labelY": 6
            });
        }
        return rows;
    }

    // With IconAlignment.end the row is the label and then the icon
    // (text_button.dart:609-615, filled_button.dart:675-681, outlined_button.dart:584-590):
    // the label begins at the start padding and the icon follows after the gap of 8; the
    // button is as wide as with the icon at the start. In a mirrored layout the icon is on
    // the left.
    function test_labelButtonIconAlignment(data) {
        const stage = createStage(data.platform, false);
        const button = createButton(data.kind, stage, {
            "iconName": "add"
        });
        // IconAlignment.start is the default (text_button.dart:608, filled_button.dart:674,
        // outlined_button.dart:583)
        compare(button.iconAlignment, TextButton.Start);
        compareBox(box(button, button.iconItem), data.start, data.labelY + 1, 18, 18, "icon at the start");

        button.iconAlignment = iconAlignmentEnd(data.kind);
        fuzzyCompare(button.width, data.width, textTolerance, "tap target width");
        compareBox(box(button, button.background), 0, data.container[0], data.width, data.container[1], "container");
        compare(button.leftPadding, data.start);
        compare(button.rightPadding, data.end);
        compareBox(box(button, button.labelItem), data.start, data.labelY, 34.618, 20, "label");
        compareBox(box(button, button.iconItem), data.start + 34.618 + 8, data.labelY + 1, 18, 18, "icon");

        // mirrored: the end padding, the icon, the gap, the label, the start padding
        button.LayoutMirroring.enabled = true;
        fuzzyCompare(button.width, data.width, textTolerance, "mirrored tap target width");
        compare(button.leftPadding, data.end);
        compare(button.rightPadding, data.start);
        compareBox(box(button, button.iconItem), data.end, data.labelY + 1, 18, 18, "mirrored icon");
        compareBox(box(button, button.labelItem), data.end + 18 + 8, data.labelY, 34.618, 20, "mirrored label");

        // and with the icon at the start again it is on the right there
        button.iconAlignment = TextButton.Start;
        compareBox(box(button, button.labelItem), data.end, data.labelY, 34.618, 20, "mirrored label, start");
        compareBox(box(button, button.iconItem), data.end + 34.618 + 8, data.labelY + 1, 18, 18, "mirrored icon, start");
    }

    // The paddings are the source's: text_button.dart:564 and :536,
    // filled_button.dart:625-627 and :594, outlined_button.dart:534-538 and :513; the
    // compact density of macos takes 8 off the vertical ones and leaves the horizontal
    // ones (button_style_button.dart:529-533)
    function test_labelButtonPaddings_data(): list<var> {
        return [
            {
                "tag": "text",
                "kind": "text",
                "plain": [12, 12, 8],
                "icon": [12, 16, 8]
            },
            {
                "tag": "filled",
                "kind": "filled",
                "plain": [24, 24, 0],
                "icon": [16, 24, 0]
            },
            {
                "tag": "tonal",
                "kind": "tonal",
                "plain": [24, 24, 0],
                "icon": [16, 24, 0]
            },
            {
                "tag": "outlined",
                "kind": "outlined",
                "plain": [24, 24, 0],
                "icon": [16, 24, 0]
            },
            {
                "tag": "elevated",
                "kind": "elevated",
                "plain": [24, 24, 0],
                "icon": [16, 24, 0]
            }
        ];
    }

    function test_labelButtonPaddings(data) {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(data.kind, stage, {});
        compare(button.leftPadding, data.plain[0]);
        compare(button.rightPadding, data.plain[1]);
        compare(button.topPadding, data.plain[2]);
        compare(button.bottomPadding, data.plain[2]);
        button.icon.name = "add";
        compare(button.leftPadding, data.icon[0]);
        compare(button.rightPadding, data.icon[1]);
        // start and end follow the mirroring
        button.LayoutMirroring.enabled = true;
        compare(button.leftPadding, data.icon[1]);
        compare(button.rightPadding, data.icon[0]);
        verify(box(button, button.iconItem).x > box(button, button.labelItem).x);
        button.LayoutMirroring.enabled = false;

        // the icon at the end leaves the paddings where they are (the same lines: the
        // source's defaults do not read the alignment)
        button.iconAlignment = iconAlignmentEnd(data.kind);
        compare(button.leftPadding, data.icon[0]);
        compare(button.rightPadding, data.icon[1]);
        compare(button.topPadding, data.icon[2]);
        compare(button.bottomPadding, data.icon[2]);
        verify(box(button, button.iconItem).x > box(button, button.labelItem).x);
        button.LayoutMirroring.enabled = true;
        compare(button.leftPadding, data.icon[1]);
        compare(button.rightPadding, data.icon[0]);
        verify(box(button, button.iconItem).x < box(button, button.labelItem).x);
        button.LayoutMirroring.enabled = false;
        button.iconAlignment = TextButton.Start;

        stage.Theme.platform = Theme.MacOS;
        compare(button.leftPadding, data.icon[0]);
        compare(button.rightPadding, data.icon[1]);
        compare(button.topPadding, 0);
        compare(button.bottomPadding, 0);
    }

    // ButtonStyleButton.scaledPadding (button_style_button.dart:316-328) of the defaults:
    // text_button.dart:534-541, :558-570; filled_button.dart:592-598, :621-632;
    // outlined_button.dart:512-517, :532-543; and the gap lerpDouble(8, 4, clamp(scale, 1, 2) - 1)
    // (text_button.dart:597-611, filled_button.dart:663-668, outlined_button.dart:572-577).
    // [start, end, top and bottom]
    function test_labelButtonTextScale_data(): list<var> {
        return [
            {
                "tag": "text 0.5",
                "kind": "text",
                "scale": 0.5,
                "plain": [12, 12, 8],
                "icon": [12, 16, 8],
                "gap": 8
            },
            {
                "tag": "text 1.5",
                "kind": "text",
                "scale": 1.5,
                "plain": [10, 10, 4],
                "icon": [8, 10, 4],
                "gap": 6
            },
            {
                "tag": "text 2",
                "kind": "text",
                "scale": 2,
                "plain": [8, 8, 0],
                "icon": [4, 4, 0],
                "gap": 4
            },
            {
                "tag": "text 2.5",
                "kind": "text",
                "scale": 2.5,
                "plain": [6, 6, 0],
                "icon": [4, 4, 0],
                "gap": 4
            },
            {
                "tag": "text 3.5",
                "kind": "text",
                "scale": 3.5,
                "plain": [4, 4, 0],
                "icon": [4, 4, 0],
                "gap": 4
            },
            {
                "tag": "filled 0.5",
                "kind": "filled",
                "scale": 0.5,
                "plain": [24, 24, 0],
                "icon": [16, 24, 0],
                "gap": 8
            },
            {
                "tag": "filled 1.5",
                "kind": "filled",
                "scale": 1.5,
                "plain": [18, 18, 0],
                "icon": [12, 18, 0],
                "gap": 6
            },
            {
                "tag": "filled 2",
                "kind": "filled",
                "scale": 2,
                "plain": [12, 12, 0],
                "icon": [8, 12, 0],
                "gap": 4
            },
            {
                "tag": "filled 2.5",
                "kind": "filled",
                "scale": 2.5,
                "plain": [9, 9, 0],
                "icon": [6, 9, 0],
                "gap": 4
            },
            {
                "tag": "filled 3.5",
                "kind": "filled",
                "scale": 3.5,
                "plain": [6, 6, 0],
                "icon": [4, 6, 0],
                "gap": 4
            },
            {
                "tag": "tonal 0.5",
                "kind": "tonal",
                "scale": 0.5,
                "plain": [24, 24, 0],
                "icon": [16, 24, 0],
                "gap": 8
            },
            {
                "tag": "tonal 1.5",
                "kind": "tonal",
                "scale": 1.5,
                "plain": [18, 18, 0],
                "icon": [12, 18, 0],
                "gap": 6
            },
            {
                "tag": "tonal 2",
                "kind": "tonal",
                "scale": 2,
                "plain": [12, 12, 0],
                "icon": [8, 12, 0],
                "gap": 4
            },
            {
                "tag": "tonal 2.5",
                "kind": "tonal",
                "scale": 2.5,
                "plain": [9, 9, 0],
                "icon": [6, 9, 0],
                "gap": 4
            },
            {
                "tag": "tonal 3.5",
                "kind": "tonal",
                "scale": 3.5,
                "plain": [6, 6, 0],
                "icon": [4, 6, 0],
                "gap": 4
            },
            {
                "tag": "outlined 0.5",
                "kind": "outlined",
                "scale": 0.5,
                "plain": [24, 24, 0],
                "icon": [16, 24, 0],
                "gap": 8
            },
            {
                "tag": "outlined 1.5",
                "kind": "outlined",
                "scale": 1.5,
                "plain": [18, 18, 0],
                "icon": [12, 18, 0],
                "gap": 6
            },
            {
                "tag": "outlined 2",
                "kind": "outlined",
                "scale": 2,
                "plain": [12, 12, 0],
                "icon": [8, 12, 0],
                "gap": 4
            },
            {
                "tag": "outlined 2.5",
                "kind": "outlined",
                "scale": 2.5,
                "plain": [9, 9, 0],
                "icon": [6, 9, 0],
                "gap": 4
            },
            {
                "tag": "outlined 3.5",
                "kind": "outlined",
                "scale": 3.5,
                "plain": [6, 6, 0],
                "icon": [4, 6, 0],
                "gap": 4
            },
            {
                "tag": "elevated 0.5",
                "kind": "elevated",
                "scale": 0.5,
                "plain": [24, 24, 0],
                "icon": [16, 24, 0],
                "gap": 8
            },
            {
                "tag": "elevated 1.5",
                "kind": "elevated",
                "scale": 1.5,
                "plain": [18, 18, 0],
                "icon": [12, 18, 0],
                "gap": 6
            },
            {
                "tag": "elevated 2",
                "kind": "elevated",
                "scale": 2,
                "plain": [12, 12, 0],
                "icon": [8, 12, 0],
                "gap": 4
            },
            {
                "tag": "elevated 2.5",
                "kind": "elevated",
                "scale": 2.5,
                "plain": [9, 9, 0],
                "icon": [6, 9, 0],
                "gap": 4
            },
            {
                "tag": "elevated 3.5",
                "kind": "elevated",
                "scale": 3.5,
                "plain": [6, 6, 0],
                "icon": [4, 6, 0],
                "gap": 4
            }
        ];
    }

    function test_labelButtonTextScale(data) {
        const stage = createStage(Theme.IOS, false);
        stage.Theme.textScale = data.scale;
        const button = createButton(data.kind, stage, {});
        compare(button.leftPadding, data.plain[0]);
        compare(button.rightPadding, data.plain[1]);
        compare(button.topPadding, data.plain[2]);
        compare(button.bottomPadding, data.plain[2]);
        button.icon.name = "add";
        compare(button.leftPadding, data.icon[0]);
        compare(button.rightPadding, data.icon[1]);
        compare(button.topPadding, data.icon[2]);
        fuzzyCompare(box(button, button.labelItem).x - box(button, button.iconItem).x - 18, data.gap, 0.001, "gap");
        // the icon keeps its 18 (widgets/icon.dart:267-273)
        compare(button.iconItem.width, 18);
        // the same paddings and the same gap with the icon at the end
        button.iconAlignment = iconAlignmentEnd(data.kind);
        compare(button.leftPadding, data.icon[0]);
        compare(button.rightPadding, data.icon[1]);
        compare(button.topPadding, data.icon[2]);
        fuzzyCompare(box(button, button.iconItem).x - box(button, button.labelItem).x - button.labelItem.width, data.gap, 0.001, "gap, icon at the end");
        button.iconAlignment = TextButton.Start;
        // and back at 1
        stage.Theme.textScale = 1;
        compare(button.leftPadding, data.kind === "text" ? 12 : 16);
        fuzzyCompare(box(button, button.labelItem).x - box(button, button.iconItem).x - 18, 8, 0.001, "gap at 1");
    }

    function test_labelButtonLineAtATextScale_data(): list<var> {
        return [
            {
                "tag": "text",
                "kind": "text"
            },
            {
                "tag": "filled",
                "kind": "filled"
            },
            {
                "tag": "outlined",
                "kind": "outlined"
            },
            {
                "tag": "elevated",
                "kind": "elevated"
            }
        ];
    }

    // The label's line at a text scale is the multiple of the scaled size before it is
    // rounded (flutter 3.47.9: painting/text_style.dart:1349, :1419-1420): labelLarge
    // (14 and 1.43, typography_defaults_m3.g.dart:102-108) at 1.1 has a font of 15 (15.4) and a line
    // of 22 (15.4 * 1.43 = 22.02), not 21 (15 * 1.43). A size the app gives keeps the
    // multiple of that size.
    function test_labelButtonLineAtATextScale(data) {
        const stage = createStage(Theme.IOS, false);
        stage.Theme.textScale = 1.1;
        const button = createButton(data.kind, stage, {
            "text": "Label"
        });
        const content = button.contentItem as ButtonContent;
        compare(button.font.pixelSize, 15);
        compare(content.lineHeight, 22);
        compare((button.labelItem as Text).height, 22);
        button.font.pixelSize = 20;
        compare(content.lineHeight, 29);
    }

    // tools/golden/reference/icon_button/<variant>.enabled.<platform>.light.json: the
    // container is 40 x 40 on both platforms, the icon 24, the tap target 48 x 48 on ios
    function test_iconButtonSizes_data(): list<var> {
        const rows = [];
        const variants = [["standard", IconButton.Standard], ["filled", IconButton.Filled], ["filled tonal", IconButton.FilledTonal], ["outlined", IconButton.Outlined]];
        for (const variant of variants) {
            rows.push({
                "tag": variant[0] + ", ios",
                "variant": variant[1],
                "platform": Theme.IOS,
                "tap": 48,
                "inset": 4
            });
            rows.push({
                "tag": variant[0] + ", macos",
                "variant": variant[1],
                "platform": Theme.MacOS,
                "tap": 40,
                "inset": 0
            });
        }
        return rows;
    }

    function test_iconButtonSizes(data) {
        const stage = createStage(data.platform, false);
        const button = createButton("icon", stage, {
            "variant": data.variant
        }) as IconButton;
        compare(button.width, data.tap);
        compare(button.height, data.tap);
        compare(box(button, button.background), Qt.rect(data.inset, data.inset, 40, 40));
        compare(button.topInset, data.inset);
        compare(button.leftInset, data.inset);
        compare(button.rightInset, data.inset);
        compare(button.bottomInset, data.inset);
        verify(button.iconItem);
        compare(box(button, button.iconItem), Qt.rect(data.inset + 8, data.inset + 8, 24, 24));
        // padding (generated/icon_button_defaults_m3.g.dart:78-79), also at the compact
        // density: the icon button has the standard one (:104)
        compare(button.leftPadding, 8);
        compare(button.topPadding, 8);
    }

    function test_iconButtonIconSize() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton("icon", stage, {
            "iconSize": 18
        }) as IconButton;
        compare(box(button, button.iconItem), Qt.rect(15, 15, 18, 18));
        compare(box(button, button.background), Qt.rect(4, 4, 40, 40));
        // a larger icon makes the container grow: 8 + 40 + 8
        button.iconSize = 40;
        compare(box(button, button.background), Qt.rect(0, 0, 56, 56));
        compare(box(button, button.iconItem), Qt.rect(8, 8, 40, 40));
        compare((button.iconItem as Icon).size, 40);
    }

    // The source hands a size it is given through to the container
    // (button_style_button.dart:725-730): no inset in a direction with a size
    function test_givenSizeIsTheContainers() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton("filled", stage, {});
        button.width = 200;
        compare(box(button, button.background), Qt.rect(0, 4, 200, 40));
        // the label stays its own size, in the middle
        const label = box(button, button.labelItem);
        fuzzyCompare(label.width, 34.618, textTolerance);
        fuzzyCompare(label.x + label.width / 2, 100, 0.001);
        button.height = 60;
        compare(box(button, button.background), Qt.rect(0, 0, 200, 60));
        compare(box(button, button.labelItem).y, 20);
        button.height = 40;
        compare(box(button, button.background), Qt.rect(0, 0, 200, 40));
    }

    // A padding an app sets is the source's padding: the size follows it
    function test_paddingsOfTheApp() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton("filled", stage, {
            "leftPadding": 40,
            "rightPadding": 60
        });
        fuzzyCompare(button.width, 134.618, textTolerance);
        fuzzyCompare(box(button, button.labelItem).x, 40, 0.001);
        button.topPadding = 10;
        button.bottomPadding = 10;
        compare(button.height, 40);
    }

    // The action of a snack bar in the source: TextButton.styleFrom(overlayColor: color)
    // with foregroundColor and backgroundColor (snack_bar.dart:208-212), and a padding
    // that is symmetric and horizontal only, so 0 above and below (snack_bar.dart:769-772)
    function test_snackBarAction() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton("text", stage, {
            "text": "Undo",
            "foregroundColor": "#d0bcff",
            "overlayColor": "#80d0bcff",
            "backgroundColor": "#00000000",
            "leftPadding": 8,
            "rightPadding": 8,
            "topPadding": 0,
            "bottomPadding": 0
        }) as TextButton;
        const container = button.background as ButtonContainer;
        const label = button.labelItem as Text;
        tryColor(() => label.color, "#d0bcff", "label");
        // the overlay at 0.1, 0.08 and 0.1 whatever its own alpha
        // (text_button.dart:267-273)
        compare(container.overlayColor, Qt.color("#d0bcff"));
        compare(container.pressedOpacity, 0.1);
        compare(container.hoverOpacity, 0.08);
        compare(container.focusOpacity, 0.1);
        compare(container.color, Qt.rgba(0, 0, 0, 0));

        // the container is at its minimum, 64 x 40, in a tap target of 64 x 48
        compare(button.width, 64);
        compare(button.height, 48);
        compare(box(button, container), Qt.rect(0, 4, 64, 40));
        compare(button.leftPadding, 8);
        compare(button.rightPadding, 8);
        const line = box(button, label);
        fuzzyCompare(line.x + line.width / 2, 32, 0.001);
        compare(line.y, 14);
        compare(line.height, 20);

        // a longer label: the padding decides
        button.text = "Undo the change";
        fuzzyCompare(button.width, label.width + 16, 0.001);
        fuzzyCompare(box(button, label).x, 8, 0.001);
        compare(box(button, container), Qt.rect(0, 4, button.width, 40));

        // a transparent overlay switches the state layer off (text_button.dart:266)
        button.overlayColor = "#00d0bcff";
        compare(container.overlayColor.a, 0);
    }

    function colorRows(): list<var> {
        const rows = [];
        for (const kind of ["text", "filled", "tonal", "outlined", "elevated"]) {
            for (const dark of [false, true]) {
                rows.push({
                    "tag": kind + (dark ? ", dark" : ", light"),
                    "kind": kind,
                    "dark": dark
                });
            }
        }
        return rows;
    }

    function test_labelButtonColors_data(): list<var> {
        return colorRows();
    }

    // generated/text_button_defaults_m3.g.dart, filled_button_defaults_m3.g.dart,
    // filled_tonal_button_defaults_m3.g.dart, outlined_button_defaults_m3.g.dart,
    // elevated_button_defaults_m3.g.dart:
    // backgroundColor, foregroundColor, overlayColor, elevation, shadowColor, side
    function test_labelButtonColors(data) {
        const stage = createStage(Theme.MacOS, data.dark);
        const scheme = stage.Theme.colorScheme;
        const transparent = Qt.rgba(0, 0, 0, 0);
        const expected = {
            "text": {
                "foreground": scheme.primary,
                "background": transparent,
                "disabledBackground": transparent,
                "outline": transparent,
                "disabledOutline": transparent,
                "shadow": transparent
            },
            "filled": {
                "foreground": scheme.onPrimary,
                "background": scheme.primary,
                "disabledBackground": withOpacity(scheme.onSurface, 0.12),
                "outline": transparent,
                "disabledOutline": transparent,
                "shadow": scheme.shadow
            },
            "tonal": {
                "foreground": scheme.onSecondaryContainer,
                "background": scheme.secondaryContainer,
                "disabledBackground": withOpacity(scheme.onSurface, 0.12),
                "outline": transparent,
                "disabledOutline": transparent,
                "shadow": scheme.shadow
            },
            "outlined": {
                "foreground": scheme.primary,
                "background": transparent,
                "disabledBackground": transparent,
                "outline": scheme.outline,
                "disabledOutline": withOpacity(scheme.onSurface, 0.12),
                "shadow": transparent
            },
            "elevated": {
                "foreground": scheme.primary,
                "background": scheme.surfaceContainerLow,
                "disabledBackground": withOpacity(scheme.onSurface, 0.12),
                "outline": transparent,
                "disabledOutline": transparent,
                "shadow": scheme.shadow
            }
        }[data.kind];
        const button = createButton(data.kind, stage, {
            "iconName": "add"
        });
        const container = button.background as ButtonContainer;
        const label = button.labelItem as Text;
        const icon = button.iconItem as Icon;

        compare(label.color, expected.foreground);
        compare(icon.color, expected.foreground);
        compare(container.color, expected.background);
        compare(outlineShown(container), expected.outline);
        if (container.outline !== null)
            compare(container.outline.strokeWidth, 1);
        // StadiumBorder
        compare(container.radius, Shapes.full);
        // the overlay: the foreground color at 0.1 pressed, 0.08 hovered, 0.1 focused
        compare(container.overlayColor, expected.foreground);
        compare(container.pressedOverlayColor, expected.foreground);
        compare(container.pressedOpacity, 0.1);
        compare(container.hoverOpacity, 0.08);
        compare(container.focusOpacity, 0.1);
        compare(container.elevation, restElevation(data.kind));
        compare(container.shadowColor, expected.shadow);

        button.enabled = false;
        // onSurface at 0.38 in all five
        tryColor(() => label.color, withOpacity(scheme.onSurface, 0.38), "disabled label");
        tryColor(() => icon.color, withOpacity(scheme.onSurface, 0.38), "disabled icon");
        compareDisabledFill(data.kind, container, expected.disabledBackground);
        tryColor(() => outlineShown(container), expected.disabledOutline, "disabled outline");
        compare(container.elevation, 0);

        // and back, with the theme of the other brightness
        button.enabled = true;
        const primaryBefore = scheme.primary;
        stage.Theme.brightness = data.dark ? Theme.Light : Theme.Dark;
        const primaryAfter = stage.Theme.colorScheme.primary;
        verify(!Qt.colorEqual(primaryAfter, primaryBefore));
        if (data.kind === "text" || data.kind === "outlined" || data.kind === "elevated")
            tryColor(() => label.color, primaryAfter, "label after the change of theme");
    }

    function test_filledButtonElevation_data(): list<var> {
        return [
            {
                "tag": "filled",
                "kind": "filled"
            },
            {
                "tag": "tonal",
                "kind": "tonal"
            }
        ];
    }

    // generated/filled_button_defaults_m3.g.dart:66-81: 1 while hovered, 0 while pressed
    // or disabled
    function test_filledButtonElevation(data) {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(data.kind, stage, {
            "x": 20,
            "y": 20
        });
        const container = button.background as ButtonContainer;
        compare(container.elevation, 0);
        mouseMove(button, button.width / 2, button.height / 2);
        tryCompare(container, "hovered", true);
        compare(container.elevation, 1);
        // shown after its 200 ms (material.dart:544-545)
        tryCompare(container, "animatedElevation", 1);
        mousePress(button);
        testCase.skipIfActivationLost();
        compare(container.elevation, 0);
        mouseRelease(button);
        testCase.skipIfActivationLost();
        compare(container.elevation, 1);
        button.enabled = false;
        compare(container.elevation, 0);
        button.enabled = true;
        mouseMove(stage, 300, 250);
        tryCompare(container, "hovered", false);
        compare(container.elevation, 0);
    }

    // generated/elevated_button_defaults_m3.g.dart:66-81: 0 while disabled, 1 while pressed,
    // 3 while hovered, 1 while focused and at rest, in this order; the shadow follows over
    // 200 ms (material.dart:544-545)
    function test_elevatedButtonElevation() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton("elevated", stage, {
            "x": 20,
            "y": 20
        }) as ElevatedButton;
        const container = button.background as ButtonContainer;
        mouseMove(stage, 300, 250);
        compare(container.elevation, 1);
        // made with its shadow, without a way there
        compare(container.animatedElevation, 1);
        verify(container.shadow);
        compare(container.shadow.elevation, 1);
        compare(container.shadow.color, stage.Theme.colorScheme.shadow);

        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        compare(container.elevation, 1);
        mouseMove(button, button.width / 2, button.height / 2);
        tryCompare(container, "hovered", true);
        compare(container.elevation, 3);
        verify(container.animatedElevation < 3);
        tryCompare(container, "animatedElevation", 3);
        compare(container.shadow.elevation, 3);
        mousePress(button);
        testCase.skipIfActivationLost();
        compare(container.elevation, 1);
        mouseRelease(button);
        testCase.skipIfActivationLost();
        compare(container.elevation, 3);
        button.enabled = false;
        compare(container.elevation, 0);
        tryCompare(container, "animatedElevation", 0);
        button.enabled = true;
        mouseMove(stage, 300, 250);
        tryCompare(container, "hovered", false);
        compare(container.elevation, 1);
        tryCompare(container, "animatedElevation", 1);

        // made disabled: no shadow, and the disabled fill from the start
        const disabled = createButton("elevated", stage, {
            "enabled": false
        }) as ElevatedButton;
        const plain = disabled.background as ButtonContainer;
        compare(plain.shadow, null);
        compare(plain.color, withOpacity(stage.Theme.colorScheme.onSurface, 0.12));
    }

    // An opaque fill that becomes translucent as the elevation goes to 0 changes after the
    // elevation (button_style_button.dart:535-561). The moment itself: tst_elevatedbutton.cpp.
    function test_elevatedButtonDisabledFill() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("elevated", stage, {}) as ElevatedButton;
        const container = button.background as ButtonContainer;
        const faint = withOpacity(scheme.onSurface, 0.12);
        button.enabled = false;
        compare(container.color, scheme.surfaceContainerLow);
        tryCompare(container, "color", faint);
        compare(container.animatedElevation, 0);
        // enabled again: at once
        button.enabled = true;
        compare(container.color, scheme.surfaceContainerLow);
        // and at once from an opaque fill to another opaque one
        tryCompare(container, "animatedElevation", 1);
        button.disabledBackgroundColor = "#c0c0c0";
        button.enabled = false;
        compare(container.color, Qt.color("#c0c0c0"));
        // a fill that changes while the button is disabled does not wait
        tryCompare(container, "animatedElevation", 0);
        button.disabledBackgroundColor = "#40c0c0c0";
        compare(container.color, Qt.color("#40c0c0c0"));
    }

    // A text button has no elevation when hovered (generated/text_button_defaults_m3.g.dart:62)
    function test_otherButtonsHaveNoElevation() {
        const stage = createStage(Theme.MacOS, false);
        for (const kind of ["text", "outlined", "icon"]) {
            const button = createButton(kind, stage, {
                "x": 20,
                "y": 20
            });
            mouseMove(button, button.width / 2, button.height / 2);
            tryCompare(button.background as ButtonContainer, "hovered", true);
            compare((button.background as ButtonContainer).elevation, 0);
            mouseMove(stage, 300, 250);
            button.destroy();
        }
    }

    function hoverRows(): list<var> {
        return [
            {
                "tag": "text",
                "kind": "text"
            },
            {
                "tag": "filled",
                "kind": "filled"
            },
            {
                "tag": "tonal",
                "kind": "tonal"
            },
            {
                "tag": "outlined",
                "kind": "outlined"
            },
            {
                "tag": "icon",
                "kind": "icon"
            },
            {
                "tag": "elevated",
                "kind": "elevated"
            }
        ];
    }

    // The elevation a hover gives: 1 for the filled buttons, 3 for the elevated one, 0 for
    // the others (filled_button_defaults_m3.g.dart:66-81, elevated_button_defaults_m3.g.dart:74-76,
    // text_button_defaults_m3.g.dart:62)
    function hoverElevation(kind: string): real {
        return kind === "elevated" ? 3 : kind === "filled" || kind === "tonal" ? 1 : 0;
    }

    // The elevation at rest and while pressed: 1 for the elevated button
    // (elevated_button_defaults_m3.g.dart:71-73, 80), 0 for the others
    function restElevation(kind: string): real {
        return kind === "elevated" ? 1 : 0;
    }

    // The fill of a button that was just disabled: there at once, but for the elevated
    // button, which has it once its shadow is gone (test_elevatedButtonDisabledFill)
    function compareDisabledFill(kind: string, container: ButtonContainer, expected: color) {
        if (kind === "elevated")
            tryCompare(container, "color", expected);
        compare(container.color, expected);
    }

    function test_mouseHovers_data(): list<var> {
        return hoverRows();
    }

    // A mouse over the button shows the hovered state layer (ink_well.dart:1379-1390), in
    // the filled buttons with elevation 1; also on a touch platform's theme
    function test_mouseHovers(data) {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(data.kind, stage, {
            "x": 20,
            "y": 20
        });
        const container = button.background as ButtonContainer;
        mouseMove(stage, 300, 250);
        verify(!container.hovered);
        compare(container.elevation, restElevation(data.kind));
        mouseMove(button, button.width / 2, button.height / 2);
        tryCompare(container, "hovered", true);
        compare(container.elevation, hoverElevation(data.kind));
        mouseMove(stage, 300, 250);
        tryCompare(container, "hovered", false);
        compare(container.elevation, restElevation(data.kind));
    }

    function test_touchDoesNotHover_data(): list<var> {
        return hoverRows();
    }

    // A finger is no hover (flutter 3.47.9: rendering/mouse_tracker.dart:302): no hovered
    // state layer and no hover elevation while it lies on the button, also where a mouse
    // rests over it, and the button still takes the press and the click
    function test_touchDoesNotHover(data) {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(data.kind, stage, {
            "x": 20,
            "y": 20
        });
        const container = button.background as ButtonContainer;
        clicks.target = button;
        clicks.clear();
        mouseMove(stage, 300, 250);
        const touch = touchEvent(button);
        touch.press(0, button).commit();
        testCase.skipIfActivationLost();
        verify(button.down);
        verify(!container.hovered);
        compare(container.elevation, restElevation(data.kind));
        touch.release(0, button).commit();
        testCase.skipIfActivationLost();
        verify(!button.down);
        verify(!container.hovered);
        compare(container.elevation, restElevation(data.kind));
        compare(clicks.count, 1);

        // a mouse rests over the button: hovered, until a finger goes down
        mouseMove(button, button.width / 2 + 2, button.height / 2);
        tryCompare(container, "hovered", true);
        compare(container.elevation, hoverElevation(data.kind));
        touch.press(0, button).commit();
        testCase.skipIfActivationLost();
        verify(button.down);
        verify(!container.hovered);
        compare(container.elevation, restElevation(data.kind));
        touch.release(0, button).commit();
        testCase.skipIfActivationLost();
        compare(clicks.count, 2);
        // after the touch the mouse hovers again
        mouseMove(button, button.width / 2 + 4, button.height / 2);
        tryCompare(container, "hovered", true);
        compare(container.elevation, hoverElevation(data.kind));
    }

    function test_disabledDoesNotHover_data(): list<var> {
        return hoverRows();
    }

    // A disabled button shows no hover (ink_well.dart:1381) and no elevation
    // (filled_button_defaults_m3.g.dart:66-81)
    function test_disabledDoesNotHover(data) {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(data.kind, stage, {
            "x": 20,
            "y": 20,
            "enabled": false
        });
        const container = button.background as ButtonContainer;
        mouseMove(stage, 300, 250);
        mouseMove(button, button.width / 2, button.height / 2);
        verify(!container.hovered);
        compare(container.elevation, 0);
        // enabled again under the resting mouse: hovered
        button.enabled = true;
        tryCompare(container, "hovered", true);
        // and disabled while hovered: no more
        button.enabled = false;
        verify(!container.hovered);
        compare(container.elevation, 0);
    }

    // The outline of the focused outlined button is primary
    // (generated/outlined_button_defaults_m3.g.dart:105-107)
    function test_outlinedButtonFocusedOutline() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("outlined", stage, {});
        const container = button.background as ButtonContainer;
        compare(container.outlineColor, scheme.outline);
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        compare(container.outlineColor, scheme.primary);
        tryColor(() => outlineShown(container), scheme.primary, "focused outline");
        button.focus = false;
        compare(container.outlineColor, scheme.outline);
    }

    // sideColor is bound to the side of the defaults per state
    // (generated/outlined_button_defaults_m3.g.dart:100-109)
    function test_outlinedButtonSideColorDefaults() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("outlined", stage, {}) as OutlinedButton;
        const container = button.background as ButtonContainer;
        compare(button.sideColor, scheme.outline);
        compare(container.outlineColor, scheme.outline);
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        compare(button.sideColor, scheme.primary);
        compare(container.outlineColor, scheme.primary);
        button.focus = false;
        button.enabled = false;
        compare(button.sideColor, withOpacity(scheme.onSurface, 0.12));
        compare(container.outlineColor, withOpacity(scheme.onSurface, 0.12));
        tryColor(() => outlineShown(container), withOpacity(scheme.onSurface, 0.12), "disabled outline");
    }

    // A side given to styleFrom holds in every state, focused and disabled included
    // (outlined_button.dart:230, 279)
    function test_outlinedButtonSideColorHoldsInEveryState() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("outlined", stage, {
            "focusPolicy": Qt.StrongFocus,
            "sideColor": scheme.error
        }) as OutlinedButton;
        const container = button.background as ButtonContainer;
        compare(container.outlineColor, scheme.error);
        tryColor(() => outlineShown(container), scheme.error, "enabled outline");
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        compare(container.outlineColor, scheme.error);
        tryColor(() => outlineShown(container), scheme.error, "focused outline");
        button.focus = false;
        button.enabled = false;
        compare(container.outlineColor, scheme.error);
        tryColor(() => outlineShown(container), scheme.error, "disabled outline");
    }

    function test_labelButtonOverrides_data(): list<var> {
        return [
            {
                "tag": "text",
                "kind": "text",
                "disabledFollowsBackground": true
            },
            {
                "tag": "filled",
                "kind": "filled",
                "disabledFollowsBackground": false
            },
            {
                "tag": "outlined",
                "kind": "outlined",
                "disabledFollowsBackground": true
            },
            {
                "tag": "elevated",
                "kind": "elevated",
                "disabledFollowsBackground": false
            }
        ];
    }

    // styleFrom: text_button.dart:253-274, filled_button.dart:323-338,
    // outlined_button.dart:245-262, elevated_button.dart:258-268, 283-284
    function test_labelButtonOverrides(data) {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(data.kind, stage, {
            "iconName": "add",
            "foregroundColor": "#006400",
            "backgroundColor": "#ffff00"
        });
        const container = button.background as ButtonContainer;
        const label = button.labelItem as Text;
        const icon = button.iconItem as Icon;
        compare(label.color, Qt.color("#006400"));
        compare(icon.color, Qt.color("#006400"));
        compare(container.color, Qt.color("#ffff00"));
        // the overlay follows the foreground color
        compare(container.overlayColor, Qt.color("#006400"));
        compare(button.overlayColor, Qt.color("#006400"));
        compare(container.hoverOpacity, 0.08);

        // the disabled colors stay the defaults, but a text or outlined button keeps a
        // backgroundColor that has no disabledBackgroundColor beside it
        button.enabled = false;
        tryColor(() => label.color, withOpacity(scheme.onSurface, 0.38), "disabled label");
        compareDisabledFill(data.kind, container, data.disabledFollowsBackground ? Qt.color("#ffff00") : withOpacity(scheme.onSurface, 0.12));

        button.disabledForegroundColor = "#808080";
        button.disabledBackgroundColor = "#c0c0c0";
        tryColor(() => label.color, "#808080", "own disabled label");
        tryColor(() => icon.color, "#808080", "own disabled icon");
        compare(container.color, Qt.color("#c0c0c0"));

        // an overlay color of its own, opaque whatever its alpha; transparent is off
        button.enabled = true;
        button.overlayColor = "#40ff0000";
        compare(container.overlayColor, Qt.color("#ff0000"));
        compare(container.pressedOverlayColor, Qt.color("#ff0000"));
        tryColor(() => label.color, "#006400", "label beside an own overlay");
        button.overlayColor = "#00000000";
        compare(container.overlayColor.a, 0);
    }

    function test_filledButtonTonal() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("filled", stage, {}) as FilledButton;
        compare(button.tonal, false);
        const container = button.background as ButtonContainer;
        compare(container.color, scheme.primary);
        button.tonal = true;
        compare(container.color, scheme.secondaryContainer);
        tryColor(() => (button.labelItem as Text).color, scheme.onSecondaryContainer, "tonal label");
    }

    function test_iconButtonColors_data(): list<var> {
        const rows = [];
        const variants = [["standard", IconButton.Standard], ["filled", IconButton.Filled], ["filledTonal", IconButton.FilledTonal], ["outlined", IconButton.Outlined]];
        for (const variant of variants) {
            for (const dark of [false, true]) {
                rows.push({
                    "tag": variant[0] + (dark ? ", dark" : ", light"),
                    "name": variant[0],
                    "variant": variant[1],
                    "dark": dark
                });
            }
        }
        return rows;
    }

    // generated/icon_button_defaults_m3.g.dart, filled_icon_button_defaults_m3.g.dart,
    // filled_tonal_icon_button_defaults_m3.g.dart, outlined_icon_button_defaults_m3.g.dart.
    // Each row of a variant: foreground, background, disabled background, overlay,
    // pressed overlay, focus opacity, outline, disabled outline; for the plain button, the
    // toggle button that is off and the one that is on.
    function test_iconButtonColors(data) {
        const stage = createStage(Theme.MacOS, data.dark);
        const scheme = stage.Theme.colorScheme;
        const none = Qt.rgba(0, 0, 0, 0);
        const faint = withOpacity(scheme.onSurface, 0.12);
        const table = {
            "standard": {
                "plain": [scheme.onSurfaceVariant, none, none, scheme.onSurfaceVariant, scheme.onSurfaceVariant, 0.1, none, none],
                "off": [scheme.onSurfaceVariant, none, none, scheme.onSurfaceVariant, scheme.onSurfaceVariant, 0.1, none, none],
                "on": [scheme.primary, none, none, scheme.primary, scheme.primary, 0.1, none, none]
            },
            "filled": {
                "plain": [scheme.onPrimary, scheme.primary, faint, scheme.onPrimary, scheme.onPrimary, 0.1, none, none],
                "off": [scheme.primary, scheme.surfaceContainerHighest, faint, scheme.primary, scheme.primary, 0.1, none, none],
                "on": [scheme.onPrimary, scheme.primary, faint, scheme.onPrimary, scheme.onPrimary, 0.1, none, none]
            },
            "filledTonal": {
                "plain": [scheme.onSecondaryContainer, scheme.secondaryContainer, faint, scheme.onSecondaryContainer, scheme.onSecondaryContainer, 0.1, none, none],
                "off": [scheme.onSurfaceVariant, scheme.surfaceContainerHighest, faint, scheme.onSurfaceVariant, scheme.onSurfaceVariant, 0.1, none, none],
                "on": [scheme.onSecondaryContainer, scheme.secondaryContainer, faint, scheme.onSecondaryContainer, scheme.onSecondaryContainer, 0.1, none, none]
            },
            "outlined": {
                "plain": [scheme.onSurfaceVariant, none, none, scheme.onSurfaceVariant, scheme.onSurface, 0.08, scheme.outline, faint],
                "off": [scheme.onSurfaceVariant, none, none, scheme.onSurfaceVariant, scheme.onSurface, 0.08, scheme.outline, faint],
                "on": [scheme.onInverseSurface, scheme.inverseSurface, faint, scheme.onInverseSurface, scheme.onInverseSurface, 0.08, none, none]
            }
        }[data.name];
        const button = createButton("icon", stage, {
            "variant": data.variant
        }) as IconButton;
        const container = button.background as ButtonContainer;
        const icon = button.iconItem as Icon;

        const modes = [["plain", false, false], ["off", true, false], ["on", true, true]];
        for (const mode of modes) {
            const what = data.tag + ", " + mode[0];
            const row = table[mode[0]];
            button.enabled = true;
            button.checkable = mode[1];
            button.checked = mode[2];
            tryColor(() => icon.color, row[0], what + ": icon");
            compare(button.color, row[0], what + ": color");
            compare(container.color, row[1], what + ": background");
            compare(container.overlayColor, row[3], what + ": overlay");
            compare(container.pressedOverlayColor, row[4], what + ": pressed overlay");
            compare(container.pressedOpacity, 0.1, what + ": pressed opacity");
            compare(container.hoverOpacity, 0.08, what + ": hover opacity");
            compare(container.focusOpacity, row[5], what + ": focus opacity");
            compare(container.outlineColor, row[6], what + ": outline");
            tryColor(() => outlineShown(container), row[6], what + ": outline shown");
            compare(container.elevation, 0);
            compare(container.radius, Shapes.full);

            button.enabled = false;
            tryColor(() => icon.color, withOpacity(scheme.onSurface, 0.38), what + ": disabled icon");
            compare(container.color, row[2], what + ": disabled background");
            compare(container.outlineColor, row[7], what + ": disabled outline");
        }
    }

    // isSelected is checkable and checked: a button that is not checkable is a plain
    // button whatever checked says, and selectedIcon shows only while the toggle is on
    // (icon_button.dart:821-822, 1011)
    function test_iconButtonToggle() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("icon", stage, {
            "iconName": "bookmark_border",
            "selectedIcon": "bookmark"
        }) as IconButton;
        const icon = button.iconItem as Icon;
        compare(button.variant, IconButton.Standard);
        compare(button.checkable, false);
        compare(icon.name, "bookmark_border");
        mouseClick(button);
        compare(button.checked, false);
        compare(icon.name, "bookmark_border");

        button.checkable = true;
        compare(icon.name, "bookmark_border");
        mouseClick(button);
        compare(button.checked, true);
        compare(icon.name, "bookmark");
        tryColor(() => icon.color, scheme.primary, "selected icon");
        mouseClick(button);
        compare(button.checked, false);
        compare(icon.name, "bookmark_border");
        tryColor(() => icon.color, scheme.onSurfaceVariant, "unselected icon");

        // without a selected icon the icon stays
        button.selectedIcon = "";
        button.checked = true;
        compare(icon.name, "bookmark_border");
    }

    // IconButton.color and disabledColor (icon_button.dart:739-748, 800-801)
    function test_iconButtonOverrides() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton("icon", stage, {
            "variant": IconButton.Outlined,
            "color": "#006400"
        }) as IconButton;
        const container = button.background as ButtonContainer;
        const icon = button.iconItem as Icon;
        compare(icon.color, Qt.color("#006400"));
        // the overlay follows it in every state, at 0.1, 0.08, 0.1
        compare(container.overlayColor, Qt.color("#006400"));
        compare(container.pressedOverlayColor, Qt.color("#006400"));
        compare(container.focusOpacity, 0.1);
        // selected too
        button.checkable = true;
        button.checked = true;
        compare(icon.color, Qt.color("#006400"));
        compare(container.overlayColor, Qt.color("#006400"));
        // the fill and the outline are not the color's business
        compare(container.color, scheme.inverseSurface);

        button.enabled = false;
        tryColor(() => icon.color, withOpacity(scheme.onSurface, 0.38), "disabled icon");
        button.disabledColor = "#808080";
        tryColor(() => icon.color, "#808080", "own disabled icon");
    }

    function test_keyboard_data(): list<var> {
        return [
            {
                "tag": "text",
                "kind": "text"
            },
            {
                "tag": "filled",
                "kind": "filled"
            },
            {
                "tag": "outlined",
                "kind": "outlined"
            },
            {
                "tag": "icon",
                "kind": "icon"
            },
            {
                "tag": "elevated",
                "kind": "elevated"
            }
        ];
    }

    function test_keyboard(data) {
        const stage = createStage(Theme.MacOS, false);
        const first = createButton(data.kind, stage, {
            "focusPolicy": Qt.StrongFocus
        });
        const second = createButton(data.kind, stage, {
            "x": 150,
            "focusPolicy": Qt.StrongFocus
        });
        clicks.target = second;
        clicks.clear();
        first.forceActiveFocus(Qt.TabFocusReason);
        verify(first.activeFocus);
        verify(first.visualFocus);
        // The tab key reaches buttons where the system lets it reach every control; on
        // macOS that is a setting of the user.
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            second.forceActiveFocus(Qt.TabFocusReason);
        verify(second.activeFocus);
        verify(second.visualFocus);
        verify(!first.visualFocus);
        keyClick(Qt.Key_Space);
        compare(clicks.count, 1);
        // a click with the mouse shows no focus
        first.forceActiveFocus(Qt.MouseFocusReason);
        verify(first.activeFocus);
        verify(!first.visualFocus);
        // a disabled button takes no key
        first.enabled = false;
        clicks.target = first;
        clicks.clear();
        keyClick(Qt.Key_Space);
        compare(clicks.count, 0);
    }

    function test_returnAndEnter_data(): list<var> {
        return [
            {
                "tag": "text",
                "kind": "text"
            },
            {
                "tag": "filled",
                "kind": "filled"
            },
            {
                "tag": "tonal",
                "kind": "tonal"
            },
            {
                "tag": "outlined",
                "kind": "outlined"
            },
            {
                "tag": "icon",
                "kind": "icon"
            },
            {
                "tag": "elevated",
                "kind": "elevated"
            }
        ];
    }

    // Return and Enter activate the button as Space does: the source's ActivateIntent
    // (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348)
    function test_returnAndEnter(data) {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(data.kind, stage, {
            "focusPolicy": Qt.StrongFocus
        });
        clicks.target = button;
        clicks.clear();
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.activeFocus);
        keyClick(Qt.Key_Return);
        compare(clicks.count, 1, "Return");
        keyClick(Qt.Key_Enter);
        compare(clicks.count, 2, "Enter");
        verify(!button.down);
        // a disabled button takes no key
        button.enabled = false;
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        compare(clicks.count, 2, "disabled");
    }

    // A checkable icon button toggles on Return and Enter, as on Space
    function test_returnAndEnterToggleAnIconButton() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton("icon", stage, {
            "focusPolicy": Qt.StrongFocus,
            "checkable": true
        }) as IconButton;
        clicks.target = button;
        clicks.clear();
        toggles.target = button;
        toggles.clear();
        button.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Return);
        verify(button.checked);
        compare(toggles.count, 1);
        compare(clicks.count, 1);
        keyClick(Qt.Key_Enter);
        verify(!button.checked);
        compare(toggles.count, 2);
        compare(clicks.count, 2);
        keyClick(Qt.Key_Space);
        verify(button.checked);
        compare(toggles.count, 3);
        compare(clicks.count, 3);
    }

    function test_clickAnywhereInTheTapTarget() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton("icon", stage, {}) as IconButton;
        clicks.target = button;
        clicks.clear();
        // outside the container, inside the control
        mouseClick(button, 1, 1);
        compare(clicks.count, 1);
        mouseClick(button, 24, 24);
        compare(clicks.count, 2);
    }

    // Role and name are tested in tst_accessible.cpp, with accessibility switched on.
    // Here: the text of an icon button is not drawn, and the line of a label button is
    // not an element of its own.
    function test_textOfAnIconButtonIsNotDrawn() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton("icon", stage, {
            "text": "Save"
        }) as IconButton;
        compare(button.contentItem.implicitWidth, 24);
        compare(button.width, 40);
        compare((button.contentItem as ButtonContent).labelItem, null);
        const labelled = createButton("text", stage, {});
        compare(labelled.labelItem.Accessible.ignored, true);
    }

    function labelRows(): list<var> {
        const rows = [];
        for (const kind of ["text", "filled", "outlined", "elevated"]) {
            rows.push({
                "tag": kind,
                "kind": kind,
                "iconName": ""
            });
            rows.push({
                "tag": kind + " with icon",
                "kind": kind,
                "iconName": "add"
            });
        }
        return rows;
    }

    // The room of the label in a button: inside the paddings, beside the icon and the gap
    // (button_style_button.dart:563-572, text_button.dart:609-615)
    function labelRoom(button: T.Control): real {
        const content = button.contentItem as ButtonContent;
        return content.width - (content.hasIcon ? content.iconSize + content.spacing : 0);
    }

    // The container's height around lines of the label: the padded content, at least the
    // minimum height 40 changed by the density (button_style_button.dart:501-508). The
    // filled and the outlined button have no vertical padding (filled_button.dart,
    // outlined_button.dart: horizontal only), so two lines of 20 are just the minimum 40
    // and leave such a button as high as one line; from three lines on it grows.
    function containerHeightFor(button: Item, lines: int): real {
        const control = button as T.Control;
        const minimum = 40 + control.Theme.visualDensity.baseSizeAdjustment.y;
        return Math.max(minimum, lines * 20 + control.topPadding + control.bottomPadding);
    }

    function test_narrowButtonWrapsItsLabel_data(): list<var> {
        return labelRows();
    }

    // A label too long for its button wraps, as the source's Text with its default soft
    // wrap does, and the button grows with its lines
    function test_narrowButtonWrapsItsLabel(data) {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(data.kind, stage, {
            "width": 140,
            "text": "Label label label label",
            "iconName": data.iconName
        });
        const label = button.labelItem as Text;
        const content = button.contentItem as ButtonContent;
        verify(label.implicitWidth > labelRoom(button));
        fuzzyCompare(label.width, labelRoom(button), 0.001, "label as wide as the room");
        compare(label.lineCount, 2);
        compare(label.height, 40);
        compare(label.truncated, false);
        compare(content.implicitHeight, 40);
        compare(button.background.height, containerHeightFor(button, 2));
        compare(button.height, containerHeightFor(button, 2));
        // the label after the icon and its gap, both centered vertically
        const labelBox = box(button, label);
        fuzzyCompare(labelBox.x, button.leftPadding + (data.iconName !== "" ? 26 : 0), 0.001, "label x");
        if (data.iconName !== "") {
            const iconBox = box(button, button.iconItem);
            fuzzyCompare(iconBox.x, button.leftPadding, 0.001, "icon x");
            fuzzyCompare(iconBox.y + 9, labelBox.y + 20, 0.001, "icon centered beside the lines");
        }

        // more lines, a higher button
        button.text = "Label label label label label label label";
        verify(label.lineCount >= 3);
        compare(label.height, label.lineCount * 20);
        verify(button.height > containerHeightFor(button, 1));
        compare(button.height, containerHeightFor(button, label.lineCount));

        // the icon at the end: the label, as wide as the same room, and then the gap and
        // the icon (text_button.dart:614, filled_button.dart:680, outlined_button.dart:589)
        if (data.iconName !== "") {
            const lines = label.lineCount;
            button.iconAlignment = iconAlignmentEnd(data.kind);
            fuzzyCompare(label.width, labelRoom(button), 0.001, "label as wide as the room, icon at the end");
            compare(label.lineCount, lines);
            compare(button.height, containerHeightFor(button, lines));
            const endLabelBox = box(button, label);
            const endIconBox = box(button, button.iconItem);
            fuzzyCompare(endLabelBox.x, button.leftPadding, 0.001, "label x, icon at the end");
            fuzzyCompare(endIconBox.x, button.leftPadding + labelRoom(button) + 8, 0.001, "icon x, icon at the end");
            fuzzyCompare(endIconBox.x + 18, button.width - button.rightPadding, 0.001, "icon ends at the end padding");
            fuzzyCompare(endIconBox.y + 9, endLabelBox.y + lines * 10, 0.001, "icon centered beside the lines, icon at the end");
        }
    }

    function test_elideRight_data(): list<var> {
        return labelRows();
    }

    // With elide the label is one line ending in an ellipsis, as the source's
    // TextOverflow.ellipsis cuts the first line that is too wide (flutter 3.47.9:
    // painting/text_painter.dart:928-943, rendering/paragraph.dart:377)
    function test_elideRight(data) {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(data.kind, stage, {
            "width": 140,
            "text": "Label label label label",
            "iconName": data.iconName
        });
        compare(button.elide, Text.ElideNone);
        const label = button.labelItem as Text;
        button.elide = Text.ElideRight;
        compare(label.elide, Text.ElideRight);
        compare(label.lineCount, 1);
        verify(label.truncated);
        compare(label.height, 20);
        fuzzyCompare(label.width, labelRoom(button), 0.001, "label as wide as the room");
        compare(button.height, containerHeightFor(button, 1));
        // a label that fits is not cut
        button.text = "Label";
        verify(!label.truncated);
        fuzzyCompare(label.width, label.implicitWidth, 0.001, "short label");
    }

    function test_wideButtonKeepsItsLabel_data(): list<var> {
        return labelRows();
    }

    // In a button wider than its content the label keeps its own width and the content
    // stands in the middle (button_style_button.dart:565-568)
    function test_wideButtonKeepsItsLabel(data) {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(data.kind, stage, {
            "width": 300,
            "iconName": data.iconName
        });
        const label = button.labelItem as Text;
        const content = button.contentItem as ButtonContent;
        fuzzyCompare(label.width, label.implicitWidth, 0.001, "own width");
        compare(label.lineCount, 1);
        compare(label.height, 20);
        compare(button.height, containerHeightFor(button, 1));
        const rowWidth = (data.iconName !== "" ? 26 : 0) + label.implicitWidth;
        fuzzyCompare(content.implicitWidth, rowWidth, 0.001, "implicit width");
        const labelBox = box(content, label);
        fuzzyCompare(labelBox.x, (content.width - rowWidth) / 2 + (data.iconName !== "" ? 26 : 0), 0.001, "centered");
    }

    // In a mirrored layout the icon is on the right and the label, as wide as the room,
    // on its left, its lines at its right edge
    function test_narrowButtonMirrored() {
        const stage = createStage(Theme.MacOS, false);
        for (const kind of ["text", "filled", "outlined", "elevated"]) {
            const button = createButton(kind, stage, {
                "width": 140,
                "text": "Label label label label",
                "iconName": "add"
            });
            button.LayoutMirroring.enabled = true;
            verify(button.mirrored, kind);
            const label = button.labelItem as Text;
            const content = button.contentItem as ButtonContent;
            fuzzyCompare(label.width, labelRoom(button), 0.001, kind + " label width");
            fuzzyCompare(box(content, label).x, 0, 0.001, kind + " label x");
            fuzzyCompare(box(content, button.iconItem).x, content.width - 18, 0.001, kind + " icon x");
            compare(label.effectiveHorizontalAlignment, Text.AlignRight, kind);
            compare(label.lineCount, 2, kind);
            button.elide = Text.ElideRight;
            compare(label.lineCount, 1, kind);
            verify(label.truncated, kind);
            // the icon at the end is on the left there, the label on its right
            button.iconAlignment = iconAlignmentEnd(kind);
            fuzzyCompare(label.width, labelRoom(button), 0.001, kind + " label width, icon at the end");
            fuzzyCompare(box(content, button.iconItem).x, 0, 0.001, kind + " icon x, icon at the end");
            fuzzyCompare(box(content, label).x, 26, 0.001, kind + " label x, icon at the end");
            compare(label.effectiveHorizontalAlignment, Text.AlignRight, kind);
        }
    }

    function test_parts() {
        const stage = createStage(Theme.IOS, false);
        for (const kind of ["text", "filled", "tonal", "outlined", "elevated"]) {
            const button = createButton(kind, stage, {});
            verify(button.background instanceof ButtonContainer, kind);
            verify(button.contentItem instanceof ButtonContent, kind);
            verify(button.labelItem instanceof Text, kind);
            compare(button.iconItem, null, kind);
            button.icon.name = "add";
            verify(button.iconItem instanceof Icon, kind);
            compare(button.iconItem.width, 18, kind);
            compare(button.iconItem.height, 18, kind);
            compare(button.labelItem.height, 20, kind);
            // no label, no line
            button.text = "";
            compare(button.labelItem, null, kind);
            compare(button.contentItem.implicitWidth, 18, kind);
        }
        const iconButton = createButton("icon", stage, {}) as IconButton;
        verify(iconButton.background instanceof ButtonContainer);
        verify(iconButton.iconItem instanceof Icon);
        compare(iconButton.iconItem.width, 24);
        iconButton.icon.name = "";
        compare(iconButton.iconItem, null);
    }

    name: "Buttons"
    when: windowShown
    width: 400
    height: 300

    FontLoader {
        id: regular

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
        id: medium

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Medium.ttf")
    }

    SignalSpy {
        id: clicks

        signalName: "clicked"
    }

    SignalSpy {
        id: toggles

        signalName: "toggled"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: textComponent

        TextButton {
            text: "Label"
        }
    }

    Component {
        id: filledComponent

        FilledButton {
            text: "Label"
        }
    }

    Component {
        id: tonalComponent

        FilledButton {
            text: "Label"
            tonal: true
        }
    }

    Component {
        id: outlinedComponent

        OutlinedButton {
            text: "Label"
        }
    }

    Component {
        id: elevatedComponent

        ElevatedButton {
            text: "Label"
        }
    }

    Component {
        id: iconComponent

        IconButton {
            icon.name: "bookmark_border"
        }
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
