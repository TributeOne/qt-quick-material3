// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// SegmentedButton and ButtonSegment: the sizes of the button and its segments per platform
// (segmented_button.dart, the TextButton of each segment), a width that is given, labels
// that wrap, the colors per state against the generated defaults
// (generated/segmented_button_defaults_m3.g.dart), the selected icon, the paddings,
// segments without a label, the rules of the selection, the mouse and the keyboard, the
// mirrored layout and the disabled button and segment. The role, the name and the selected
// state as assistive technology sees them: tst_accessible.cpp. The pixels of the dividers,
// the rounded ends and the icons of segments without a label:
// tst_segmentedbuttonpixels.qml.
//
// The labels are set in Roboto, the family of the reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile; a test that presses calls skipIfActivationLost() after the press.
    // Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
        selections.clear();
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    // A place below which Theme is set, as an app sets it on a window or an item
    component Stage: Item {
        width: 480
        height: 280
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
    }

    function createStage(platform: int, dark: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        return stage;
    }

    // Three segments "Day", "Week", "Month", the second selected
    function createButton(stage: Item, properties: var): SegmentedButton {
        const button = createTemporaryObject(threeComponent, stage, properties) as SegmentedButton;
        verify(button);
        selections.target = button;
        selections.clear();
        return button;
    }

    // The same with an icon in each segment
    function createIconButton(stage: Item, properties: var): SegmentedButton {
        const button = createTemporaryObject(iconsComponent, stage, properties) as SegmentedButton;
        verify(button);
        selections.target = button;
        selections.clear();
        return button;
    }

    function segment(button: SegmentedButton, index: int): SegmentedButtonSegment {
        const item = button.itemAt(index) as SegmentedButtonSegment;
        verify(item, "segment " + index);
        return item;
    }

    function container(button: SegmentedButton, index: int): ButtonContainer {
        return testCase.segment(button, index).background as ButtonContainer;
    }

    // The icon in the label's place of a segment without a label
    function ownIcon(button: SegmentedButton, index: int): Icon {
        return testCase.segment(button, index).labelItem as Icon;
    }

    function labelOf(button: SegmentedButton, index: int): Text {
        return testCase.segment(button, index).labelItem as Text;
    }

    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, opacity);
    }

    // Whether two colors are the same to the 8 bits per channel a Text keeps of its color
    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function labelColorIs(button: SegmentedButton, index: int, expected: color): bool {
        return testCase.sameColor(testCase.labelOf(button, index).color, expected);
    }

    // The color of a label, which follows a change over 200 ms
    function tryLabelColor(button: SegmentedButton, index: int, expected: color, what: string) {
        tryVerify(() => testCase.labelColorIs(button, index, expected), 2000);
        verify(testCase.labelColorIs(button, index, expected), what + ": " + testCase.labelOf(button, index).color + ", expected " + expected);
    }

    // The box of a part in the coordinates of the item
    function box(item: Item, part: Item): rect {
        return part.mapToItem(item, Qt.rect(0, 0, part.width, part.height));
    }

    function compareBox(actual: rect, expected: var, what: string) {
        fuzzyCompare(actual.x, expected[0], 0.001, what + " x");
        fuzzyCompare(actual.y, expected[1], 0.001, what + " y");
        fuzzyCompare(actual.width, expected[2], 0.001, what + " width");
        fuzzyCompare(actual.height, expected[3], 0.001, what + " height");
    }

    // The width of the TextButton of a segment by its content: the minimum width 64 less
    // the density (text_button_defaults_m3.g.dart:69-70, button_style_button.dart:501-508)
    // and the label with the paddings 12 and 12, or with the check (18), the gap (8) and
    // the paddings 12 and 16 (text_button.dart:465, segmented_button.dart:604-627)
    function segmentWidthFor(button: SegmentedButton, index: int, minimumWidth: real): real {
        const item = testCase.segment(button, index);
        const label = item.labelItem as Text;
        const content = item.iconItem ? 12 + 18 + 8 + label.implicitWidth + 16 : 12 + label.implicitWidth + 12;
        return Math.max(minimumWidth, content);
    }

    function selectionAt(index: int): var {
        return selections.signalArguments[index][0];
    }

    function compareSelection(index: int, expected: var, what: string) {
        const actual = testCase.selectionAt(index);
        compare(actual.length, expected.length, what + ": " + JSON.stringify(actual));
        for (let i = 0; i < expected.length; ++i)
            compare(actual[i], expected[i], what + ": " + JSON.stringify(actual));
    }

    // The Tab key goes to the item: pressed where the system lets it reach every control,
    // and given as the key would give it where the system keeps it to text fields and
    // lists (a setting of macOS; full keyboard access is off on the machine these tests
    // were written on)
    function tabTo(item: Item) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            item.forceActiveFocus(Qt.TabFocusReason);
    }

    function test_robotoIsLoaded() {
        compare(regular.status, FontLoader.Ready);
        compare(medium.status, FontLoader.Ready);
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {});
        compare(labelOf(button, 0).fontInfo.family, "Roboto");
        // labelLarge (generated/segmented_button_defaults_m3.g.dart:18)
        compare(labelOf(button, 0).font.pixelSize, 14);
        compare(labelOf(button, 0).font.weight, Font.Medium);
    }

    function test_parts() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {});
        compare(button.segments.length, 3);
        verify(button.background instanceof Outline);
        for (let i = 0; i < 3; ++i) {
            const item = segment(button, i);
            verify(item.background instanceof ButtonContainer, "container " + i);
            verify(item.labelItem instanceof Text, "label " + i);
            compare(item.text, ["Day", "Week", "Month"][i]);
        }
        compare(button.itemAt(3), null);
        compare(button.itemAt(-1), null);
        verify(button.dividerAt(0));
        verify(button.dividerAt(1));
        compare(button.dividerAt(2), null);
        // only the selected segment has an icon: the check
        compare(segment(button, 0).iconItem, null);
        verify(segment(button, 1).iconItem instanceof Icon);
        compare(segment(button, 2).iconItem, null);
    }

    // The sizes: every segment as wide as the widest TextButton of them
    // (segmented_button.dart:970-990), the button that wide times their number
    // (:1027-1032); the segments as high as the TextButton with its tap target (48 where
    // the theme pads it, button_style_button.dart:606-617), the outline a stadium of the
    // TextButton's minimum height with the density in its middle (segmented_button.dart:
    // 688-703, 1082-1084), each segment's fill inside the outline's stroke of 1 (:1085-1088,
    // flutter: painting/stadium_border.dart:86-91), rounded at the outer ends only
    function test_sizes_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 48,
                borderTop: 4,
                borderHeight: 40,
                minimumWidth: 64
            },
            {
                tag: "android",
                platform: Theme.Android,
                height: 48,
                borderTop: 4,
                borderHeight: 40,
                minimumWidth: 64
            },
            {
                // compact density: 8 off the height and the minimum width
                // (theme_data.dart:3454-3468), no padding of the tap target
                tag: "macos",
                platform: Theme.MacOS,
                height: 32,
                borderTop: 0,
                borderHeight: 32,
                minimumWidth: 56
            }
        ];
    }

    function test_sizes(data: var) {
        const stage = createStage(data.platform, false);
        const button = createButton(stage, {});
        let widest = 0;
        for (let i = 0; i < 3; ++i)
            widest = Math.max(widest, segmentWidthFor(button, i, data.minimumWidth));
        // the selected segment with its check is the widest here
        fuzzyCompare(widest, segmentWidthFor(button, 1, data.minimumWidth), 0.001, "widest");
        fuzzyCompare(button.implicitWidth, 3 * widest, 0.001, "implicit width");
        fuzzyCompare(button.width, 3 * widest, 0.001, "width");
        compare(button.implicitHeight, data.height);
        compare(button.height, data.height);
        compareBox(box(button, button.background), [0, data.borderTop, 3 * widest, data.borderHeight], "outline");
        compare((button.background as Outline).radius, Shapes.full);
        compare((button.background as Outline).strokeWidth, 1);

        const inner = data.borderHeight - 2;
        for (let i = 0; i < 3; ++i) {
            const item = segment(button, i);
            compareBox(box(button, item), [i * widest, 0, widest, data.height], "segment " + i);
            const fill = container(button, i);
            const left = i === 0 ? 1 : 0;
            const right = i === 2 ? 1 : 0;
            compareBox(box(button, fill), [i * widest + left, data.borderTop + 1, widest - left - right, inner], "fill " + i);
            compare(fill.topLeftRadius, i === 0 ? inner / 2 : 0, "top left radius " + i);
            compare(fill.bottomLeftRadius, i === 0 ? inner / 2 : 0, "bottom left radius " + i);
            compare(fill.topRightRadius, i === 2 ? inner / 2 : 0, "top right radius " + i);
            compare(fill.bottomRightRadius, i === 2 ? inner / 2 : 0, "bottom right radius " + i);
            // the line of the label in the middle of the segment's height
            const label = box(button, item.labelItem);
            compare(label.height, 20);
            compare(label.y, (data.height - 20) / 2, "label y " + i);
        }
        // the dividers on the boundaries, 1 wide and centered on them, as high as the
        // outline (segmented_button.dart:1137-1145)
        for (let k = 0; k < 2; ++k)
            compareBox(box(button, button.dividerAt(k)), [(k + 1) * widest - 0.5, data.borderTop, 1, data.borderHeight], "divider " + k);
    }

    // The widths follow the selection: the check widens the segment it is shown in, and
    // the segments are made equal again at once (segmented_button.dart:582-586, 970-990)
    function test_widthFollowsTheSelection() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {
            selected: [0]
        });
        const before = button.width;
        fuzzyCompare(before, 3 * segmentWidthFor(button, 0, 64), 0.001, "Day with the check is the widest");
        button.showSelectedIcon = false;
        let widest = 0;
        for (let i = 0; i < 3; ++i)
            widest = Math.max(widest, segmentWidthFor(button, i, 64));
        fuzzyCompare(button.width, 3 * widest, 0.001, "no check");
        verify(button.width < before);
    }

    // A width that is given is split in equal parts, wider or narrower than the
    // segments' own (segmented_button.dart:975-982); in the narrower one the label beside
    // the check wraps, and every segment is as high as that one (:984-990)
    function test_givenWidth_data(): var {
        return [
            {
                tag: "wider",
                width: 360,
                height: 48
            },
            {
                tag: "narrower",
                width: 210,
                height: 0
            }
        ];
    }

    function test_givenWidth(data: var) {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {
            width: data.width
        });
        verify(data.width > button.implicitWidth === (data.tag === "wider"));
        const part = data.width / 3;
        // the paddings 8 and 8 around the lines of the label beside the check
        const lines = labelOf(button, 1).lineCount;
        verify(lines > 1 === (data.tag === "narrower"), "lines: " + lines);
        const height = Math.max(48, 16 + 20 * lines);
        if (data.height > 0)
            compare(height, data.height);
        compare(button.height, height);
        for (let i = 0; i < 3; ++i)
            compareBox(box(button, segment(button, i)), [i * part, 0, part, height], "segment " + i);
        compareBox(box(button, button.background), [0, 4, data.width, height - 8], "outline");
        compareBox(box(button, button.dividerAt(0)), [part - 0.5, 4, 1, height - 8], "divider");
    }

    // A label that does not fit its segment wraps, the segments become as high as the
    // tallest of them at their width (segmented_button.dart:984-990), and the outline
    // grows with them, the padding of the tap target staying (:697-703, 1082-1084)
    function test_wrapMakesItTaller() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {
            width: 300
        });
        // 76 of room beside the paddings: the label takes two lines
        button.segments[0].label = "Longer labels";
        const label = labelOf(button, 0);
        tryCompare(label, "lineCount", 2);
        compare(labelOf(button, 1).lineCount, 1);
        // 8 + two lines of 20 + 8, more than the minimum and the tap target
        compare(button.implicitHeight, 56);
        compare(button.height, 56);
        for (let i = 0; i < 3; ++i)
            compare(segment(button, i).height, 56, "segment " + i);
        compareBox(box(button, button.background), [0, 4, 300, 48], "outline");
        compareBox(box(button, container(button, 0)), [1, 5, 99, 46], "fill");
        compare(container(button, 0).topLeftRadius, 23);
        // and back on one line
        button.segments[0].label = "Day";
        tryCompare(button, "height", 48);
    }

    // The source paints every segment clipped to the stadium inside the outline
    // (segmented_button.dart:1082-1103). Only a label or an icon can reach out of it, so the
    // clip is drawn while one does: here the label of the middle segment, of more lines than
    // a button of a given height has room for. The pixels: tst_segmentedbuttonpixels.qml.
    function test_clipWhileContentOverflows() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {
            width: 300
        });
        const clip = findChild(button, "segmentClip") as Item;
        verify(clip);
        verify(!clip.visible, "one line fits");
        button.height = 48;
        button.segments[1].label = "Longer labels";
        tryVerify(() => labelOf(button, 1).lineCount > 1);
        // the lines of 20 in the 32 between the paddings reach out of the stadium from 5 to
        // 43
        const lines = labelOf(button, 1).lineCount;
        fuzzyCompare(box(button, labelOf(button, 1)).y, 24 - 10 * lines, 0.001, "label top");
        tryCompare(clip, "visible", true);
        // the stadium's box, with one more around it for the antialiased edge
        compareBox(box(button, clip), [0, 4, 300, 40], "clip");
        // on one line again, or with the room the lines need, nothing reaches out
        button.segments[1].label = "Day";
        tryCompare(clip, "visible", false);
        button.segments[1].label = "Longer labels";
        tryCompare(clip, "visible", true);
        button.height = 16 + 20 * lines;
        tryCompare(clip, "visible", false);
    }

    function test_colors_data(): var {
        return [
            {
                tag: "light",
                dark: false
            },
            {
                tag: "dark",
                dark: true
            }
        ];
    }

    // generated/segmented_button_defaults_m3.g.dart: background secondaryContainer while
    // selected and none else (19-27), foreground onSecondaryContainer and onSurface
    // (28-55), which the icon follows, the overlay the foreground at 0.1, 0.08 and 0.1
    // (56-79), the outline (83-88); while disabled no fill, also when selected, the
    // foreground onSurface at 0.38 and the outline onSurface at 0.12
    function test_colors(data: var) {
        const stage = createStage(Theme.MacOS, data.dark);
        const scheme = stage.Theme.colorScheme;
        const transparent = Qt.rgba(0, 0, 0, 0);
        const button = createButton(stage, {});
        const outline = button.background as Outline;

        compare(container(button, 1).color, scheme.secondaryContainer);
        compare(labelOf(button, 1).color, scheme.onSecondaryContainer);
        compare((segment(button, 1).iconItem as Icon).color, scheme.onSecondaryContainer);
        compare(container(button, 1).overlayColor, scheme.onSecondaryContainer);
        for (const i of [0, 2]) {
            compare(container(button, i).color, transparent);
            compare(labelOf(button, i).color, scheme.onSurface);
            compare(container(button, i).overlayColor, scheme.onSurface);
        }
        for (let i = 0; i < 3; ++i) {
            const fill = container(button, i);
            compare(fill.pressedOpacity, 0.1);
            compare(fill.hoverOpacity, 0.08);
            compare(fill.focusOpacity, 0.1);
            compare(fill.elevation, 0);
            // the segment's TextButton has no side (text_button_defaults_m3.g.dart:99)
            compare(fill.outlineColor, transparent);
        }
        compare(outline.color, scheme.outline);
        compare((button.dividerAt(0) as Rectangle).color, scheme.outline);
        compare((button.dividerAt(1) as Rectangle).color, scheme.outline);

        // the selection moves: the fill at once, the labels over 200 ms
        button.selected = [2];
        compare(container(button, 2).color, scheme.secondaryContainer);
        compare(container(button, 1).color, transparent);
        tryLabelColor(button, 2, scheme.onSecondaryContainer, "newly selected");
        tryLabelColor(button, 1, scheme.onSurface, "no longer selected");

        // the whole button disabled
        button.enabled = false;
        const disabled = withOpacity(scheme.onSurface, 0.38);
        for (let i = 0; i < 3; ++i) {
            compare(container(button, i).color, transparent, "disabled fill " + i);
            tryLabelColor(button, i, disabled, "disabled label " + i);
        }
        compare((segment(button, 2).iconItem as Icon).name, "check");
        compare(outline.color, withOpacity(scheme.onSurface, 0.12));
        compare((button.dividerAt(0) as Rectangle).color, withOpacity(scheme.onSurface, 0.12));
    }

    // One disabled segment: its own colors are the disabled ones, the outline and the
    // dividers beside it keep the enabled side (segmented_button.dart:643, 1137-1141); a
    // divider between two disabled segments has the disabled side, and the outline of a
    // button whose segments are all disabled too (:1166-1168)
    function test_disabledSegments() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(stage, {
            selected: [0]
        });
        const outline = button.background as Outline;
        const disabledSide = withOpacity(scheme.onSurface, 0.12);
        button.segments[0].enabled = false;
        verify(!segment(button, 0).enabled);
        verify(segment(button, 1).enabled);
        compare(container(button, 0).color, Qt.rgba(0, 0, 0, 0));
        tryLabelColor(button, 0, withOpacity(scheme.onSurface, 0.38), "disabled segment");
        compare(labelOf(button, 1).color, scheme.onSurface);
        compare(outline.color, scheme.outline);
        compare((button.dividerAt(0) as Rectangle).color, scheme.outline);

        button.segments[1].enabled = false;
        compare((button.dividerAt(0) as Rectangle).color, disabledSide);
        compare((button.dividerAt(1) as Rectangle).color, scheme.outline);
        compare(outline.color, scheme.outline);

        button.segments[2].enabled = false;
        compare((button.dividerAt(1) as Rectangle).color, disabledSide);
        compare(outline.color, disabledSide);
    }

    // The check replaces the segment's icon while it is selected and showSelectedIcon is
    // true (segmented_button.dart:575-586, generated/segmented_button_defaults_m3.g.dart:95);
    // 18 pixels (:82)
    function test_selectedIcon() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {});
        const check = segment(button, 1).iconItem as Icon;
        compare(check.name, "check");
        compare(check.width, 18);
        compare(check.height, 18);
        button.selectedIconName = "done";
        compare((segment(button, 1).iconItem as Icon).name, "done");
        button.showSelectedIcon = false;
        compare(segment(button, 1).iconItem, null);

        const withIcons = createIconButton(stage, {
            y: 100
        });
        compare((segment(withIcons, 0).iconItem as Icon).name, "today");
        compare((segment(withIcons, 1).iconItem as Icon).name, "check");
        compare((segment(withIcons, 2).iconItem as Icon).name, "calendar_month");
        // without the check the selected segment shows its own icon
        withIcons.showSelectedIcon = false;
        compare((segment(withIcons, 1).iconItem as Icon).name, "date_range");
    }

    // The paddings of the segment's TextButton: 12 and 8 without an icon
    // (text_button.dart:465), 12 at the start and 16 at the end with one, the check
    // included (segmented_button.dart:604-614); the compact density takes 8 off the
    // vertical ones (button_style_button.dart:529-533)
    function test_paddings() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {});
        const plain = segment(button, 0);
        const checked = segment(button, 1);
        compare(plain.leftPadding, 12);
        compare(plain.rightPadding, 12);
        compare(plain.topPadding, 8);
        compare(plain.bottomPadding, 8);
        compare(checked.leftPadding, 12);
        compare(checked.rightPadding, 16);
        // the check, the gap of 8 and the label, in the middle of the segment
        const icon = box(checked, checked.iconItem);
        const label = box(checked, checked.labelItem);
        fuzzyCompare(label.x - icon.x, 18 + 8, 0.001, "gap");
        fuzzyCompare(icon.x, 12 + (checked.availableWidth - (26 + checked.labelItem.width)) / 2, 0.001, "centered");
        compare(icon.y, 15);

        stage.Theme.platform = Theme.MacOS;
        compare(checked.leftPadding, 12);
        compare(checked.rightPadding, 16);
        compare(checked.topPadding, 0);
        compare(checked.bottomPadding, 0);
    }

    // At a text scale above 1 the paddings shrink as a TextButton's
    // (text_button.dart:459-471), with an icon as segmented_button.dart:600-614 has them, and
    // so does the gap (:615-623): [start, end, top and bottom]
    function test_textScale_data(): var {
        return [
            {
                "tag": "1.5",
                "scale": 1.5,
                "plain": [10, 10, 4],
                "icon": [8, 10, 4],
                "gap": 6
            },
            {
                "tag": "2",
                "scale": 2,
                "plain": [8, 8, 0],
                "icon": [4, 4, 0],
                "gap": 4
            },
            {
                "tag": "3.5",
                "scale": 3.5,
                "plain": [4, 4, 0],
                "icon": [4, 4, 0],
                "gap": 4
            },
            {
                "tag": "1",
                "scale": 1,
                "plain": [12, 12, 8],
                "icon": [12, 16, 8],
                "gap": 8
            }
        ];
    }

    function test_textScale(data: var) {
        const stage = createStage(Theme.IOS, false);
        stage.Theme.textScale = data.scale;
        const button = createButton(stage, {});
        const plain = segment(button, 0);
        const checked = segment(button, 1);
        compare(plain.leftPadding, data.plain[0]);
        compare(plain.rightPadding, data.plain[1]);
        compare(plain.topPadding, data.plain[2]);
        compare(plain.bottomPadding, data.plain[2]);
        compare(checked.leftPadding, data.icon[0]);
        compare(checked.rightPadding, data.icon[1]);
        compare(checked.topPadding, data.icon[2]);
        const icon = box(checked, checked.iconItem);
        const label = box(checked, checked.labelItem);
        fuzzyCompare(label.x - icon.x, 18 + data.gap, 0.001, "gap");
    }

    // The room for the tap target takes the style's fontSize, labelLarge's 14, which the text
    // scale does not change (segmented_button.dart:683-696): 48 - max(14, 40) = 8 at every
    // scale, not 48 - 42 = 6 of a font scaled by 3
    function test_tapTargetAtATextScale() {
        const stage = createStage(Theme.IOS, false);
        for (const scale of [1, 3]) {
            stage.Theme.textScale = scale;
            const button = createButton(stage, {});
            compare(button.topInset, 4, "scale " + scale);
            compare(button.bottomInset, 4, "scale " + scale);
            button.destroy();
        }
    }

    // A tap selects the segment in place of the selected one; a tap on the only selected
    // segment does nothing (segmented_button.dart:503-526). The button reports the new
    // selection and leaves its own as it is: the app owns it.
    function test_singleSelection() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(stage, {});
        mouseClick(segment(button, 0));
        compare(selections.count, 1);
        compareSelection(0, [0], "tap on the first");
        compare(button.selected.length, 1);
        compare(button.selected[0], 1);
        // the app takes it
        button.selected = selectionAt(0);
        verify(segment(button, 0).selected);
        verify(!segment(button, 1).selected);
        // the only selected one again: nothing
        mouseClick(segment(button, 0));
        compare(selections.count, 1);
        mouseClick(segment(button, 2));
        compare(selections.count, 2);
        compareSelection(1, [2], "tap on the third");
    }

    // With emptySelectionAllowed the tap on the only selected segment takes it away
    // (segmented_button.dart:507-520)
    function test_emptySelectionAllowed() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(stage, {
            emptySelectionAllowed: true
        });
        mouseClick(segment(button, 1));
        compare(selections.count, 1);
        compareSelection(0, [], "deselected");
        button.selected = [];
        verify(!segment(button, 1).selected);
        verify(!segment(button, 1).iconItem);
        mouseClick(segment(button, 2));
        compare(selections.count, 2);
        compareSelection(1, [2], "selected from none");
    }

    // With multiSelectionEnabled a tap toggles its segment; the last one stays unless an
    // empty selection is allowed (segmented_button.dart:507-524)
    function test_multiSelection() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(stage, {
            multiSelectionEnabled: true,
            selected: [1]
        });
        mouseClick(segment(button, 2));
        compareSelection(0, [1, 2], "added");
        button.selected = [1, 2];
        verify(segment(button, 1).selected);
        verify(segment(button, 2).selected);
        mouseClick(segment(button, 1));
        compareSelection(1, [2], "removed");
        button.selected = [2];
        // the last one stays
        mouseClick(segment(button, 2));
        compare(selections.count, 2);
        button.emptySelectionAllowed = true;
        mouseClick(segment(button, 2));
        compare(selections.count, 3);
        compareSelection(2, [], "the last one with an empty selection allowed");
    }

    // The tap target is the segment's whole rectangle, also above and below the outline
    // (segmented_button.dart:1184-1202)
    function test_tapAboveTheOutline() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {});
        mouseClick(button, button.width / 6, 1);
        compare(selections.count, 1);
        compareSelection(0, [0], "above the outline");
        mouseClick(button, button.width * 5 / 6, 47);
        compare(selections.count, 2);
        compareSelection(1, [2], "below the outline");
    }

    // A disabled button and a disabled segment take no tap and no key
    // (segmented_button.dart:504-506, 643)
    function test_disabledTakesNothing() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(stage, {});
        button.segments[0].enabled = false;
        mouseClick(segment(button, 0));
        compare(selections.count, 0);
        mouseClick(segment(button, 2));
        compare(selections.count, 1);
        button.enabled = false;
        mouseClick(segment(button, 2));
        compare(selections.count, 1);
        verify(!segment(button, 2).enabled);
        segment(button, 2).forceActiveFocus(Qt.TabFocusReason);
        verify(!segment(button, 2).activeFocus);
        keyClick(Qt.Key_Space);
        compare(selections.count, 1);
    }

    // Each segment is a focus stop of its own; Space, Return and Enter select it, as they
    // activate a TextButton (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348)
    function test_keyboard() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(stage, {});
        const first = segment(button, 0);
        const third = segment(button, 2);
        first.forceActiveFocus(Qt.TabFocusReason);
        verify(first.activeFocus);
        verify(first.visualFocus);
        keyClick(Qt.Key_Space);
        compare(selections.count, 1);
        compareSelection(0, [0], "Space");
        tabTo(segment(button, 1));
        verify(segment(button, 1).activeFocus);
        verify(!first.visualFocus);
        tabTo(third);
        verify(third.activeFocus);
        keyClick(Qt.Key_Return);
        compare(selections.count, 2);
        compareSelection(1, [2], "Return");
        button.selected = [2];
        keyClick(Qt.Key_Enter);
        // the only selected one
        compare(selections.count, 2);
        first.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Enter);
        compare(selections.count, 3);
        compareSelection(2, [0], "Enter");
    }

    // A mouse over a segment shows its hovered state layer, a finger does not
    // (ink_well.dart:1379-1390); the other segments show nothing
    function test_hover() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {
            x: 20,
            y: 20
        });
        mouseMove(stage, 470, 270);
        verify(!container(button, 0).hovered);
        mouseMove(segment(button, 0), 20, 24);
        tryCompare(container(button, 0), "hovered", true);
        verify(!container(button, 1).hovered);
        mouseMove(segment(button, 2), 20, 24);
        tryCompare(container(button, 2), "hovered", true);
        tryCompare(container(button, 0), "hovered", false);
        mouseMove(stage, 470, 270);
        tryCompare(container(button, 2), "hovered", false);
    }

    // The ripple of a segment grows to half the diagonal of the TextButton's whole box and
    // moves to its middle (ink_ripple.dart:43-53, 239-244), the tap target included: the
    // SegmentedButton gives its children the full height (segmented_button.dart:1055-1068),
    // the tap target's padding hands that size on to the button inside
    // (button_style_button.dart:725-731), and only the paint is clipped to the inside of the
    // outline (segmented_button.dart:1081-1103). So the container's ripple box is the
    // segment's box.
    function test_rippleBox_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS
            },
            {
                tag: "macos",
                platform: Theme.MacOS
            }
        ];
    }

    function test_rippleBox(data: var) {
        const stage = createStage(data.platform, false);
        const button = createButton(stage, {});
        for (let index = 0; index < 3; ++index) {
            const item = testCase.segment(button, index);
            const layerBox = testCase.container(button, index).rippleRect;
            const inSegment = testCase.container(button, index).mapToItem(item, layerBox);
            testCase.compareBox(inSegment, [0, 0, item.width, item.height], data.tag + " segment " + index);
        }
    }

    // In a mirrored layout the first segment is on the right (segmented_button.dart:
    // 1070-1075), its fill rounded there, the check on the right of its label
    function test_mirrored() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, {
            width: 300
        });
        button.LayoutMirroring.enabled = true;
        verify(button.mirrored);
        for (let i = 0; i < 3; ++i) {
            const item = segment(button, i);
            verify(item.mirrored, "segment " + i);
            compareBox(box(button, item), [(2 - i) * 100, 0, 100, 48], "segment " + i);
        }
        compareBox(box(button, container(button, 0)), [200, 5, 99, 38], "first fill");
        compare(container(button, 0).topRightRadius, 19);
        compare(container(button, 0).topLeftRadius, 0);
        compareBox(box(button, container(button, 2)), [1, 5, 99, 38], "last fill");
        compare(container(button, 2).bottomLeftRadius, 19);
        compare(container(button, 2).bottomRightRadius, 0);
        // the divider after the first segment is on its left
        compareBox(box(button, button.dividerAt(0)), [199.5, 4, 1, 40], "divider 0");
        compareBox(box(button, button.dividerAt(1)), [99.5, 4, 1, 40], "divider 1");
        const checked = segment(button, 1);
        verify(box(checked, checked.iconItem).x > box(checked, checked.labelItem).x);
        compare(checked.leftPadding, 16);
        compare(checked.rightPadding, 12);
        // a click on the right selects the first segment
        mouseClick(button, 290, 24);
        compareSelection(0, [0], "first on the right");
    }

    // Segments can be changed while the button exists
    function test_segmentsChange() {
        const stage = createStage(Theme.IOS, false);
        const button = createTemporaryObject(twoComponent, stage) as SegmentedButton;
        verify(button);
        compare(button.segments.length, 2);
        verify(button.itemAt(1));
        compare(button.itemAt(2), null);
        compare(button.dividerAt(1), null);
        const third = segmentComponent.createObject(button, {
            label: "Third"
        }) as ButtonSegment;
        button.segments.push(third);
        compare(button.segments.length, 3);
        tryVerify(() => testCase.hasSegment(button, 2));
        compare(segment(button, 2).text, "Third");
        verify(button.dividerAt(1));
        compare(button.width, 3 * segment(button, 0).width);
    }

    // A segment without a label shows its icon in the label's place: the source's
    // segment.label ?? segment.icon (segmented_button.dart:580). It has no icon beside it
    // unless it is selected and shows the check (:582-586), so it has the TextButton's
    // paddings of 12 and 12 (text_button.dart:465), the icon of 18 (DEF:82) in the middle,
    // and the minimum width of 64 (text_button_defaults_m3.g.dart:69-70); with the check
    // the row of check, gap and icon and the paddings 12 and 16 (:588-627), 72 wide. Every
    // segment is as wide as the widest (:970-990).
    function test_iconOnly() {
        const stage = createStage(Theme.IOS, false);
        const button = createTemporaryObject(iconOnlyComponent, stage) as SegmentedButton;
        verify(button);
        selections.target = button;
        selections.clear();
        const plain = segment(button, 0);
        const checked = segment(button, 1);
        compare(plain.text, "");
        compare(plain.iconItem, null, "no icon beside the label");
        const own = plain.labelItem as Icon;
        verify(own instanceof Icon, "the icon in the label's place");
        compare(own.name, "today");
        compare(own.width, 18);
        compare(own.height, 18);
        compare(plain.leftPadding, 12);
        compare(plain.rightPadding, 12);
        compare(plain.topPadding, 8);
        compare(plain.bottomPadding, 8);

        compare((checked.iconItem as Icon).name, "check");
        compare((checked.labelItem as Icon).name, "date_range");
        compare(checked.leftPadding, 12);
        compare(checked.rightPadding, 16);
        compare(button.implicitWidth, 3 * 72);
        compare(button.width, 3 * 72);
        compare(button.height, 48);
        for (let i = 0; i < 3; ++i)
            compare(segment(button, i).width, 72, "segment " + i);
        // the icon alone in the middle of the segment
        compareBox(box(plain, own), [(72 - 18) / 2, 15, 18, 18], "icon alone");
        // the check, the gap of 8 and the icon fill the room between the paddings
        compareBox(box(checked, checked.iconItem), [12, 15, 18, 18], "check");
        compareBox(box(checked, checked.labelItem), [12 + 18 + 8, 15, 18, 18], "icon after the check");
        compare((segment(button, 2).labelItem as Icon).name, "calendar_month");

        // another selected icon
        button.selectedIconName = "done";
        compare((checked.iconItem as Icon).name, "done");
        compare((checked.labelItem as Icon).name, "date_range");

        // without the check the selected segment shows its own icon only, with the paddings
        // 12 and 12, and every segment has the minimum width
        button.showSelectedIcon = false;
        compare(checked.iconItem, null);
        compare((checked.labelItem as Icon).name, "date_range");
        compare(checked.leftPadding, 12);
        compare(checked.rightPadding, 12);
        compare(button.width, 3 * 64);
        compareBox(box(checked, checked.labelItem), [(64 - 18) / 2, 15, 18, 18], "selected icon alone");

        // the compact density: 8 off the minimum width and the height
        button.showSelectedIcon = true;
        stage.Theme.platform = Theme.MacOS;
        compare(button.height, 32);
        compare(button.width, 3 * 72);
        compare(plain.topPadding, 0);
        compareBox(box(plain, own), [(72 - 18) / 2, 7, 18, 18], "compact");

        // a tap selects it as any segment
        mouseClick(plain);
        compareSelection(0, [0], "tap on the icon");
    }

    // The icon in the label's place has the foreground color of the segment's state, as the
    // check does: the icon theme of the button (button_style_button.dart:423-431, 578-582),
    // which follows a change over 200 ms
    function test_iconOnlyColors() {
        const stage = createStage(Theme.MacOS, false);
        const scheme = stage.Theme.colorScheme;
        const button = createTemporaryObject(iconOnlyComponent, stage) as SegmentedButton;
        verify(button);
        selections.target = button;
        selections.clear();
        compare(testCase.ownIcon(button, 1).color, scheme.onSecondaryContainer);
        compare((segment(button, 1).iconItem as Icon).color, scheme.onSecondaryContainer);
        compare(testCase.ownIcon(button, 0).color, scheme.onSurface);
        compare(container(button, 1).color, scheme.secondaryContainer);

        button.segments[0].enabled = false;
        verify(!segment(button, 0).enabled);
        const disabled = withOpacity(scheme.onSurface, 0.38);
        tryVerify(() => testCase.sameColor(testCase.ownIcon(button, 0).color, disabled), 2000);
        mouseClick(segment(button, 0));
        compare(selections.count, 0, "a disabled segment takes no tap");

        button.enabled = false;
        tryVerify(() => testCase.sameColor(testCase.ownIcon(button, 1).color, disabled), 2000);
        compare(container(button, 1).color, Qt.rgba(0, 0, 0, 0));
        compare((segment(button, 1).iconItem as Icon).name, "check");
    }

    // Segments with and without a label in one button: each lays out its own content, and
    // all are as wide as the widest of them (segmented_button.dart:580-627, 970-990)
    function test_mixedSegments() {
        const stage = createStage(Theme.IOS, false);
        const button = createTemporaryObject(mixedComponent, stage) as SegmentedButton;
        verify(button);
        const iconOnly = segment(button, 0);
        const week = segment(button, 1);
        const month = segment(button, 2);
        compare((iconOnly.labelItem as Icon).name, "today");
        compare(iconOnly.iconItem, null);
        compare(week.text, "Week");
        compare((week.iconItem as Icon).name, "check");
        verify(week.labelItem instanceof Text);
        compare(month.text, "Month");
        compare((month.iconItem as Icon).name, "calendar_month");
        const widest = Math.max(64, 12 + 18 + 8 + (week.labelItem as Text).implicitWidth + 16, 12 + 18 + 8 + (month.labelItem as Text).implicitWidth + 16);
        fuzzyCompare(button.width, 3 * widest, 0.001, "width");
        for (let i = 0; i < 3; ++i)
            fuzzyCompare(segment(button, i).width, widest, 0.001, "segment " + i);
        compareBox(box(iconOnly, iconOnly.labelItem), [(widest - 18) / 2, 15, 18, 18], "icon alone");
        compare(iconOnly.rightPadding, 12);

        // selected, the segment without a label shows the check before its icon
        button.selected = [0];
        compare((iconOnly.iconItem as Icon).name, "check");
        compare((iconOnly.labelItem as Icon).name, "today");
        compare(iconOnly.rightPadding, 16);
        compare(week.iconItem, null);
    }

    // The icon in the label's place counts for the clip as a label does, at the place it is
    // drawn: in a button lower than the icon it reaches out of the stadium, and the clip is
    // drawn (segmented_button.dart:1082-1103); where it fits, the clip is not
    function test_iconOnlyClip() {
        const stage = createStage(Theme.IOS, false);
        const button = createTemporaryObject(iconOnlyComponent, stage) as SegmentedButton;
        verify(button);
        const clip = findChild(button, "segmentClip") as Item;
        verify(clip);
        verify(!clip.visible, "the icons fit");
        // the stadium from 5 to 19, the icons of 18 from 3 to 21
        button.height = 24;
        tryCompare(clip, "visible", true);
        button.height = 48;
        tryCompare(clip, "visible", false);
        // the stadium from 5 to 25, the icons from 6 to 24 in the content from 8 to 22
        button.height = 30;
        wait(0);
        verify(!clip.visible, "the icons fit a button 30 high");
    }

    // At the text scale 2 the paddings above and below are 0: the icons from 15 to 33 in
    // the stadium from 5 to 43
    function test_iconOnlyClipAtTextScale() {
        const stage = createStage(Theme.IOS, false);
        stage.Theme.textScale = 2;
        const button = createTemporaryObject(iconOnlyComponent, stage) as SegmentedButton;
        verify(button);
        const clip = findChild(button, "segmentClip") as Item;
        compare(segment(button, 0).topPadding, 0);
        wait(0);
        verify(!clip.visible, "the icons fit at the text scale 2");
    }

    // The compact density: no paddings above and below, the stadium from 1 to 31, the icons
    // from 7 to 25, unselected and after the check
    function test_iconOnlyClipCompact() {
        const stage = createStage(Theme.MacOS, false);
        const button = createTemporaryObject(iconOnlyComponent, stage) as SegmentedButton;
        verify(button);
        const clip = findChild(button, "segmentClip") as Item;
        compare(button.height, 32);
        compare(segment(button, 0).topPadding, 0);
        wait(0);
        verify(!clip.visible, "the icons fit the compact button");
        button.selected = [0, 2];
        wait(0);
        verify(!clip.visible, "the icons fit the compact button, selected");
        button.showSelectedIcon = false;
        wait(0);
        verify(!clip.visible, "the icons fit the compact button without the check");
    }

    // A segment needs a label or an icon, which the source asserts
    // (segmented_button.dart:30); here it is warned about, and the segment is drawn empty
    function test_segmentWithoutLabelAndIcon() {
        ignoreWarning(new RegExp("ButtonSegment: a segment needs a label or an icon"));
        const empty = createTemporaryObject(segmentComponent, testCase) as ButtonSegment;
        verify(empty);
        const labelled = createTemporaryObject(segmentComponent, testCase, {
            label: "Day"
        }) as ButtonSegment;
        verify(labelled);
        const withIcon = createTemporaryObject(segmentComponent, testCase, {
            iconName: "today"
        }) as ButtonSegment;
        verify(withIcon);
    }

    // In a mirrored layout the check is on the right of the segment's icon
    // (segmented_button.dart:620-627 in a right-to-left Row)
    function test_iconOnlyMirrored() {
        const stage = createStage(Theme.IOS, false);
        const button = createTemporaryObject(iconOnlyComponent, stage) as SegmentedButton;
        verify(button);
        button.LayoutMirroring.enabled = true;
        const checked = segment(button, 1);
        verify(checked.mirrored);
        compare(checked.leftPadding, 16);
        compare(checked.rightPadding, 12);
        compareBox(box(checked, checked.labelItem), [16, 15, 18, 18], "icon on the left");
        compareBox(box(checked, checked.iconItem), [16 + 18 + 8, 15, 18, 18], "check on the right");
        compareBox(box(segment(button, 0), segment(button, 0).labelItem), [(72 - 18) / 2, 15, 18, 18], "icon alone");
    }

    function hasSegment(button: SegmentedButton, index: int): bool {
        return button.itemAt(index) !== null;
    }

    name: "SegmentedButton"
    when: windowShown
    width: 500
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
        id: selections

        signalName: "selectionChanged"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: threeComponent

        SegmentedButton {
            selected: [1]

            ButtonSegment {
                label: "Day"
            }

            ButtonSegment {
                label: "Week"
            }

            ButtonSegment {
                label: "Month"
            }
        }
    }

    Component {
        id: iconsComponent

        SegmentedButton {
            selected: [1]

            ButtonSegment {
                label: "Day"
                iconName: "today"
            }

            ButtonSegment {
                label: "Week"
                iconName: "date_range"
            }

            ButtonSegment {
                label: "Month"
                iconName: "calendar_month"
            }
        }
    }

    Component {
        id: twoComponent

        SegmentedButton {
            selected: [0]

            ButtonSegment {
                label: "First"
            }

            ButtonSegment {
                label: "Second"
            }
        }
    }

    Component {
        id: iconOnlyComponent

        SegmentedButton {
            selected: [1]

            ButtonSegment {
                iconName: "today"
            }

            ButtonSegment {
                iconName: "date_range"
            }

            ButtonSegment {
                iconName: "calendar_month"
            }
        }
    }

    Component {
        id: mixedComponent

        SegmentedButton {
            selected: [1]

            ButtonSegment {
                iconName: "today"
            }

            ButtonSegment {
                label: "Week"
            }

            ButtonSegment {
                label: "Month"
                iconName: "calendar_month"
            }
        }
    }

    Component {
        id: segmentComponent

        ButtonSegment {}
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
