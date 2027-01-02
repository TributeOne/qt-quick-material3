// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import QtTest
import Material3

// FilterChip: the sizes of the chip per platform against the measure files of the reference
// (tools/golden/reference/filter_chip; chip.dart, ink_decoration.dart), the colors per state
// against the generated defaults (generated/filter_chip_defaults_m3.g.dart), the check mark,
// the avatar, the paddings, the text scale, the density and the tap target of the Theme, a
// size that is given, the mouse, the finger and the keyboard, the ink, the mirrored layout,
// the disabled chip, and the chip that can be deleted: its icon against the measure files
// (delete.*.json), its button, which takes the taps at the chip's end (chip.dart:1886-1909,
// 2377-2414), its keyboard and its ink. The layout and the motion as numbers:
// tst_chiplayout.cpp and tst_chipmotion.cpp; the chip at moments after a change:
// tst_filterchipanimation.cpp; the role, the name and the selected state as assistive
// technology sees them: tst_filterchipaccessible.cpp.
//
// The label is set in Roboto, the family of the reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile; a test that presses calls skipIfActivationLost() after the press.
    // Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
        toggles.clear();
        clicks.clear();
        deletes.clear();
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

    // A chip "Albums", as the reference has it
    function createChip(stage: Item, properties: var): FilterChip {
        const chip = createTemporaryObject(chipComponent, stage, properties) as FilterChip;
        verify(chip);
        toggles.target = chip;
        toggles.clear();
        clicks.target = chip;
        clicks.clear();
        deletes.target = chip;
        deletes.clear();
        return chip;
    }

    function createAvatar(): Icon {
        const icon = createTemporaryObject(avatarComponent, testCase) as Icon;
        verify(icon);
        return icon;
    }

    function container(chip: FilterChip): ChipContainer {
        const item = chip.background as ChipContainer;
        verify(item, "container");
        return item;
    }

    function content(chip: FilterChip): ChipContent {
        const item = chip.contentItem as ChipContent;
        verify(item, "content");
        return item;
    }

    function ink(chip: FilterChip): ChipInk {
        return testCase.container(chip).ink;
    }

    function labelOf(chip: FilterChip): Text {
        return chip.labelItem as Text;
    }

    function deleteIconOf(chip: FilterChip): Icon {
        const icon = chip.deleteIconItem as Icon;
        verify(icon, "delete icon");
        return icon;
    }

    function deleteButtonOf(chip: FilterChip): ChipDeleteButton {
        const button = chip.deleteButtonItem as ChipDeleteButton;
        verify(button, "delete button");
        return button;
    }

    function deleteInk(chip: FilterChip): ChipDeleteInk {
        return testCase.container(chip).deleteInk;
    }

    function isInkDown(chip: FilterChip): bool {
        return testCase.deleteButtonOf(chip).inkDown;
    }

    // The holder of the tooltip of a control
    function tooltipHolderOf(control: Item): AttachedTooltip {
        let holder = null;
        for (let i = 0; i < control.data.length; ++i) {
            if (control.data[i] instanceof AttachedTooltip)
                holder = control.data[i] as AttachedTooltip;
        }
        verify(holder, "tooltip holder");
        return holder;
    }

    // How many items of the check mark's kind, a Shape, are below the item
    function shapesIn(item: Item): int {
        let count = item instanceof Shape ? 1 : 0;
        for (let i = 0; i < item.children.length; ++i)
            count += testCase.shapesIn(item.children[i]);
        return count;
    }

    // A second chip below the one under test, which shows that the mouse's moves arrive
    function createWitness(stage: Item): FilterChip {
        const witness = createTemporaryObject(chipComponent, stage, {
            y: 60
        }) as FilterChip;
        verify(witness);
        return witness;
    }

    // The mouse comes from the witness onto the item: when the witness is no longer hovered,
    // the move has arrived
    function moveFromWitness(witness: FilterChip, item: Item, x: real, y: real) {
        mouseMove(witness.parent, 470, 270);
        mouseMove(witness, witness.width / 2, witness.height / 2);
        tryCompare(testCase.container(witness), "hovered", true);
        mouseMove(item, x, y);
        tryCompare(testCase.container(witness), "hovered", false);
    }

    function hasNoDeleteIcon(chip: FilterChip): bool {
        return chip.deleteIconItem === null;
    }

    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, opacity);
    }

    // Whether two colors are the same to the 8 bits per channel an item keeps of its color
    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(testCase.sameColor(actual, expected), what + ": " + actual + ", expected " + expected);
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

    // The width of the label as Qt lays it out, which the widths below are made of; the
    // reference has 48.561 for it
    function labelWidth(chip: FilterChip): real {
        return testCase.labelOf(chip).implicitWidth;
    }

    function isAtRest(chip: FilterChip): bool {
        return !testCase.content(chip).moving;
    }

    // The chip has ended its way after a change
    function waitForRest(chip: FilterChip) {
        tryVerify(() => testCase.isAtRest(chip), 2000);
    }

    function hasCheckmark(chip: FilterChip): bool {
        return chip.checkmarkItem !== null;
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
        const chip = createChip(stage, {});
        compare(labelOf(chip).fontInfo.family, "Roboto");
        // labelLarge (generated/filter_chip_defaults_m3.g.dart:35)
        compare(labelOf(chip).font.pixelSize, 14);
        compare(labelOf(chip).font.weight, Font.Medium);
        // the reference's label is 48.561 wide
        fuzzyCompare(labelWidth(chip), 48.561, 0.5);
    }

    function test_defaults() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        compare(chip.text, "Albums");
        // a filter chip is selected or not (filter_chip.dart:255-302): checkable from the start
        compare(chip.checkable, true);
        compare(chip.checked, false);
        compare(chip.showCheckmark, true); // generated/filter_chip_defaults_m3.g.dart:14
        compare(chip.avatar, null);
        compare(chip.tooltip, "");
        // no onDeleted; Icons.clear (filter_chip.dart:261); deleteButtonTooltip
        // (material_localizations.dart:1086)
        compare(chip.deletable, false);
        compare(chip.deleteIcon, "clear");
        compare(chip.deleteButtonTooltipMessage, "Delete");
        // padding (generated/filter_chip_defaults_m3.g.dart:100)
        compare(chip.leftPadding, 8);
        compare(chip.rightPadding, 8);
        compare(chip.topPadding, 8);
        compare(chip.bottomPadding, 8);
        compare(chip.focusPolicy, Qt.TabFocus);
    }

    function test_parts() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        verify(chip.background instanceof ChipContainer);
        verify(chip.contentItem instanceof ChipContent);
        verify(chip.labelItem instanceof Text);
        compare(labelOf(chip).text, "Albums");
        compare(chip.avatarItem, null);
        compare(chip.checkmarkItem, null);
        compare(chip.deleteIconItem, null);
        compare(chip.deleteButtonItem, null);
        // the ink is made with the first hover, focus or press
        compare(container(chip).ink, null);
        compare(container(chip).deleteInk, null);

        chip.checked = true;
        verify(chip.checkmarkItem);
        waitForRest(chip);
        verify(chip.checkmarkItem);
        chip.checked = false;
        waitForRest(chip);
        compare(chip.checkmarkItem, null);

        const avatar = createAvatar();
        chip.avatar = avatar;
        compare(chip.avatarItem, avatar);
        compare(chip.checkmarkItem, null);
    }

    // The check mark and the scrim are made while a check mark can show, and let go when it
    // has gone: most chips of a list are not selected
    function test_checkmarkIsMadeOnNeed() {
        const stage = createStage(Theme.IOS, false);
        const avatar = createAvatar();
        const chip = createChip(stage, {
            avatar: avatar
        });
        compare(shapesIn(chip), 0, "never selected");
        compare(content(chip).scrimItem, null);
        chip.checked = true;
        compare(shapesIn(chip), 1, "selected");
        verify(chip.checkmarkItem);
        verify(content(chip).scrimItem);
        waitForRest(chip);
        compare(shapesIn(chip), 1, "selected, at rest");
        // deselected: there until it has faded (chip.dart:1789, 2113-2117)
        chip.checked = false;
        compare(shapesIn(chip), 1, "on its way out");
        verify(chip.checkmarkItem);
        waitForRest(chip);
        compare(shapesIn(chip), 0, "gone");
        compare(chip.checkmarkItem, null);
        compare(content(chip).scrimItem, null);

        // a chip that shows none has none
        const plain = createChip(stage, {
            showCheckmark: false,
            checked: true,
            y: 100
        });
        compare(shapesIn(plain), 0, "showCheckmark false");
        compare(plain.checkmarkItem, null);
    }

    // label.enabled.*.light.json and selected.enabled.*.light.json: the container 38 high on
    // ios in a tap target of 48 (chip.dart:1468-1483), 34 on macos, which has the compact
    // density and no padded tap target; 82.561 wide with the label of 48.561, the label 17
    // from its left and 9 or 7 from its top; selected 20 wider, the label that much further
    // and the check mark's square of 15 at 11.5
    function test_sizes_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 48,
                containerTop: 5,
                containerHeight: 38,
                labelTop: 9
            },
            {
                tag: "android",
                platform: Theme.Android,
                height: 48,
                containerTop: 5,
                containerHeight: 38,
                labelTop: 9
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 34,
                containerTop: 0,
                containerHeight: 34,
                labelTop: 7
            }
        ];
    }

    function test_sizes(data: var) {
        const stage = createStage(data.platform, false);
        const chip = createChip(stage, {});
        const label = labelWidth(chip);
        const width = 1 + 8 + 8 + label + 8 + 8 + 1;
        fuzzyCompare(chip.implicitWidth, width, 0.001, "implicit width");
        fuzzyCompare(chip.width, width, 0.001, "width");
        compare(chip.implicitHeight, data.height);
        compare(chip.height, data.height);
        compareBox(box(chip, chip.background), [0, data.containerTop, width, data.containerHeight], "container");
        compareBox(box(chip.background, chip.labelItem), [17, data.labelTop, label, 20], "label");
        compare(chip.labelItem.baselineOffset > 0, true);

        chip.checked = true;
        waitForRest(chip);
        fuzzyCompare(chip.implicitWidth, width + 20, 0.001, "selected implicit width");
        fuzzyCompare(chip.width, width + 20, 0.001, "selected width");
        compare(chip.height, data.height);
        compareBox(box(chip, chip.background), [0, data.containerTop, width + 20, data.containerHeight], "selected container");
        compareBox(box(chip.background, chip.labelItem), [37, data.labelTop, label, 20], "selected label");
        compareBox(box(chip.background, chip.checkmarkItem), [11.5, data.labelTop + 2.5, 15, 15], "check mark");
    }

    // RoundedRectangleBorder of 8 (generated/filter_chip_defaults_m3.g.dart:13), which is
    // Shapes.small, and a side of 1 (flutter: painting/borders.dart:71)
    function test_shape() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        compare(container(chip).radius, 8);
        compare(container(chip).sideWidth, 1);
    }

    // The colors of the defaults (generated/filter_chip_defaults_m3.g.dart:35-97), over the
    // opaque surface the chip's Material paints first (material.dart:452-455,
    // theme_data.dart:548). The content of a disabled chip is drawn at 0x61 of 0xff
    // (chip.dart:41, 2089-2101).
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

    function test_colors(data: var) {
        const stage = createStage(Theme.IOS, data.dark);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, {});
        const fill = container(chip);
        const transparent = Qt.rgba(0, 0, 0, 0);

        // enabled, not selected
        compareColor(fill.color, colors.surface, "surface");
        compare(fill.fillColor.a, 0, "no fill");
        compareColor(fill.sideColor, colors.outlineVariant, "side");
        compareColor(labelOf(chip).color, colors.onSurfaceVariant, "label");
        compare(content(chip).contentOpacity, 1);
        compare(labelOf(chip).opacity, 1);

        // disabled, not selected
        chip.enabled = false;
        waitForRest(chip);
        compare(fill.fillColor.a, 0, "no fill, disabled");
        compareColor(fill.sideColor, withOpacity(colors.onSurface, 0.12), "side, disabled");
        compareColor(labelOf(chip).color, colors.onSurface, "label, disabled");
        fuzzyCompare(content(chip).contentOpacity, 0x61 / 0xff, 0.0001, "content, disabled");
        fuzzyCompare(labelOf(chip).opacity, 0x61 / 0xff, 0.0001, "label opacity, disabled");

        // disabled and selected
        chip.checked = true;
        waitForRest(chip);
        compareColor(fill.fillColor, withOpacity(colors.onSurface, 0.12), "fill, disabled and selected");
        compareColor(fill.sideColor, transparent, "side, disabled and selected");
        compareColor(labelOf(chip).color, colors.onSurface, "label, disabled and selected");
        compareColor(content(chip).checkmarkColor, colors.onSurface, "check mark, disabled and selected");

        // selected
        chip.enabled = true;
        waitForRest(chip);
        compareColor(fill.color, colors.surface, "surface, selected");
        compareColor(fill.fillColor, colors.secondaryContainer, "fill, selected");
        compareColor(fill.sideColor, transparent, "side, selected");
        compareColor(labelOf(chip).color, colors.onSecondaryContainer, "label, selected");
        compareColor(content(chip).checkmarkColor, colors.onSecondaryContainer, "check mark, selected");
        compare(content(chip).contentOpacity, 1);
    }

    // The label's color and the fill change at once, with the selection
    // (chip.dart:1153-1175, 1356-1361, 1426-1433)
    function test_colorsChangeAtOnce() {
        const stage = createStage(Theme.IOS, false);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, {});
        chip.checked = true;
        compareColor(labelOf(chip).color, colors.onSecondaryContainer, "label");
        compareColor(container(chip).fillColor, colors.secondaryContainer, "fill");
        compare(container(chip).sideColor.a, 0, "side");
        chip.checked = false;
        compareColor(labelOf(chip).color, colors.onSurfaceVariant, "label, back");
        compare(container(chip).fillColor.a, 0, "fill, back");
        compareColor(container(chip).sideColor, colors.outlineVariant, "side, back");
    }

    // The side is painted twice: by the Ink with the fill, at once, and by the Material over
    // the ink, on its way for 75 ms (chip.dart:980, 1385-1417; material.dart:203, 943-949)
    function test_foregroundSideFollows() {
        const stage = createStage(Theme.IOS, false);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, {});
        const fill = container(chip);
        compareColor(fill.animatedSideColor, colors.outlineVariant, "at rest");
        chip.checked = true;
        compare(fill.sideColor.a, 0);
        // still on its way in the moment of the change
        verify(fill.animatedSideColor.a > 0, "the foreground side in the moment of the change");
        tryVerify(() => fill.animatedSideColor.a === 0, 2000);
    }

    // The check mark: two strokes in a square of 15 (chip.dart:2133-2148), 2 * 20 / 24 wide
    // (chip.dart:42, 2122)
    function test_checkmark() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            checked: true
        });
        // selected when it is made: there at once (chip.dart:1017, 1024)
        verify(chip.checkmarkItem);
        verify(isAtRest(chip));
        const points = content(chip).checkmarkPoints;
        compare(points.length, 3);
        fuzzyCompare(points[0].x, 15 * 0.15, 0.0001);
        fuzzyCompare(points[0].y, 15 * 0.45, 0.0001);
        fuzzyCompare(points[1].x, 15 * 0.4, 0.0001);
        fuzzyCompare(points[1].y, 15 * 0.7, 0.0001);
        fuzzyCompare(points[2].x, 15 * 0.85, 0.0001);
        fuzzyCompare(points[2].y, 15 * 0.25, 0.0001);
        fuzzyCompare(content(chip).checkmarkStrokeWidth, 2 * 20 / 24, 0.0001);
        compareBox(box(chip.background, chip.checkmarkItem), [11.5, 11.5, 15, 15], "check mark");
        fuzzyCompare(chip.width, 2 + 16 + 20 + 16 + labelWidth(chip), 0.001, "width");
    }

    // showCheckmark false: a selected chip has no check mark and no room for one
    // (chip.dart:1789, 1864-1866)
    function test_withoutCheckmark() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            showCheckmark: false
        });
        const width = chip.width;
        chip.checked = true;
        waitForRest(chip);
        compare(chip.checkmarkItem, null);
        fuzzyCompare(chip.width, width, 0.001);
        compareBox(box(chip.background, chip.labelItem), [17, 9, labelWidth(chip), 20], "label");
        compareColor(container(chip).fillColor, stage.Theme.colorScheme.secondaryContainer, "fill");
        // shown from now on: the room opens
        chip.showCheckmark = true;
        verify(chip.checkmarkItem);
        fuzzyCompare(chip.width, width + 20, 0.001);
    }

    // avatar.enabled.ios.light.json and avatar.selected.ios.light.json: the avatar's icon of 18
    // (generated/filter_chip_defaults_m3.g.dart:96) in the middle of the slot of 20, at
    // [10, 10] in the container; the label at 37; selected, the check mark over it at 11.5.
    // The icon has the color of the chip's icon theme (lines 90-95).
    function test_avatar_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                top: 9
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                top: 7
            }
        ];
    }

    function test_avatar(data: var) {
        const stage = createStage(data.platform, false);
        const colors = stage.Theme.colorScheme;
        const avatar = createAvatar();
        const chip = createChip(stage, {
            avatar: avatar
        });
        compare(chip.avatarItem, avatar);
        compare(avatar.size, 18);
        compare(avatar.width, 18);
        compareColor(avatar.color, colors.primary, "avatar");
        const label = labelWidth(chip);
        fuzzyCompare(chip.width, 2 + 16 + 20 + 16 + label, 0.001, "width");
        compareBox(box(chip.background, avatar), [10, data.top + 1, 18, 18], "avatar");
        compareBox(box(chip.background, chip.labelItem), [37, data.top, label, 20], "label");
        compare(chip.checkmarkItem, null);
        compare(content(chip).scrimItem, null);

        // selected: the check mark on a scrim over the avatar (chip.dart:51, 2152-2171)
        chip.checked = true;
        waitForRest(chip);
        fuzzyCompare(chip.width, 2 + 16 + 20 + 16 + label, 0.001, "selected width");
        compareColor(avatar.color, colors.onSecondaryContainer, "selected avatar");
        compareBox(box(chip.background, chip.checkmarkItem), [11.5, data.top + 2.5, 15, 15], "check mark");
        const scrim = content(chip).scrimItem as Rectangle;
        verify(scrim);
        compareBox(box(chip.background, scrim), [9, data.top, 20, 20], "scrim");
        compare(scrim.radius, 10);
        compareColor(scrim.color, "#60191919", "scrim");
        // over the avatar, below the check mark: each in its Loader in the slot
        compare(scrim.parent.parent, avatar.parent);
        compare(chip.checkmarkItem.parent.parent, avatar.parent);
        verify(scrim.parent.z > avatar.z);
        verify(chip.checkmarkItem.parent.z > scrim.parent.z);

        chip.enabled = false;
        waitForRest(chip);
        compareColor(avatar.color, colors.onSurface, "disabled avatar");
    }

    // An avatar that is taken away is let go, one that is given later takes its place
    function test_avatarChanges() {
        const stage = createStage(Theme.IOS, false);
        const first = createAvatar();
        const second = createAvatar();
        const chip = createChip(stage, {
            avatar: first
        });
        const width = chip.width;
        verify(first.parent !== testCase);
        chip.avatar = second;
        compare(first.parent, null);
        compare(first.themeColor.a, 0);
        compareBox(box(chip.background, second), [10, 10, 18, 18], "second avatar");
        fuzzyCompare(chip.width, width, 0.001);
        chip.avatar = null;
        compare(second.parent, null);
        compare(chip.avatarItem, null);
        waitForRest(chip);
        fuzzyCompare(chip.width, width - 20, 0.001);
    }

    // An item of another kind as the avatar keeps its size and stands in the slot's middle
    function test_avatarOfAnotherKind() {
        const stage = createStage(Theme.IOS, false);
        const square = createTemporaryObject(squareComponent, testCase) as Rectangle;
        verify(square);
        const chip = createChip(stage, {
            avatar: square
        });
        compareBox(box(chip.background, square), [13, 13, 12, 12], "avatar");
    }

    // A click toggles the chip, as a tap calls onSelected with the other value
    // (chip.dart:1100-1111)
    function test_toggles() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        mouseClick(chip);
        compare(chip.checked, true);
        compare(toggles.count, 1);
        compare(clicks.count, 1);
        mouseClick(chip);
        compare(chip.checked, false);
        compare(toggles.count, 2);
        compare(clicks.count, 2);
        // what the app sets is no toggle of the user's
        chip.checked = true;
        compare(toggles.count, 2);
    }

    // On the padded tap target a tap above and below the container reaches the chip
    // (chip.dart:1468-1483, 1550-1571)
    function test_tapAboveTheContainer() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        compare(chip.topInset, 5);
        mouseClick(chip, chip.width / 2, 1);
        compare(chip.checked, true);
        mouseClick(chip, chip.width / 2, 47);
        compare(chip.checked, false);
        compare(toggles.count, 2);
    }

    // A disabled chip takes no tap and no key, and has no ink (chip.dart:997-1001, 1398-1406)
    function test_disabledTakesNothing() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            enabled: false
        });
        mouseClick(chip);
        compare(chip.checked, false);
        compare(toggles.count, 0);
        compare(clicks.count, 0);
        chip.forceActiveFocus(Qt.TabFocusReason);
        verify(!chip.activeFocus);
        moveFromWitness(createWitness(stage), chip, chip.width / 2, chip.height / 2);
        compare(container(chip).ink, null);
    }

    // The chip is a focus stop for the keyboard and not for a click; Space, Return and Enter
    // toggle it, as they activate the source's InkWell (flutter 3.47.9:
    // widgets/app.dart:1265-1267, 1346-1348)
    function test_keyboard() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {});
        mouseClick(chip);
        verify(!chip.activeFocus, "a click gives no focus");
        compare(toggles.count, 1);
        chip.forceActiveFocus(Qt.TabFocusReason);
        verify(chip.activeFocus);
        verify(chip.visualFocus);
        keyClick(Qt.Key_Space);
        compare(chip.checked, false);
        compare(toggles.count, 2);
        keyClick(Qt.Key_Return);
        compare(chip.checked, true);
        compare(toggles.count, 3);
        keyClick(Qt.Key_Enter);
        compare(chip.checked, false);
        compare(toggles.count, 4);
        compare(clicks.count, 4);
    }

    function test_tabReachesTheChip() {
        const stage = createStage(Theme.MacOS, false);
        const first = createChip(stage, {});
        const second = createChip(stage, {
            x: 200
        });
        // the next stop of the Tab key. The chain follows the system's setting: where Tab
        // reaches only text fields and lists (macOS without full keyboard access) it skips
        // every chip
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls) {
            compare(first.nextItemInFocusChain(true), second);
            compare(second.nextItemInFocusChain(false), first);
        }
        first.forceActiveFocus(Qt.TabFocusReason);
        verify(first.visualFocus);
        tabTo(second);
        verify(second.activeFocus);
        verify(second.visualFocus);
        verify(!first.visualFocus);
    }

    // The ink is the theme's, since the chip's InkWell is given no color (chip.dart:
    // 1392-1409; theme_data.dart:563-564, 597-598): hovered black at 0.04 (white in a dark
    // theme), focused at 0.12, the pressed highlight #bcbcbc at 0x66 and the splash #c8c8c8
    // at 0x66, in a dark theme both #cccccc at 0x40. A mouse over the chip shows the hover.
    function test_ink_data(): var {
        return [
            {
                tag: "light",
                dark: false,
                overlay: "#000000",
                highlight: "#66bcbcbc",
                splash: "#66c8c8c8"
            },
            {
                tag: "dark",
                dark: true,
                overlay: "#ffffff",
                highlight: "#40cccccc",
                splash: "#40cccccc"
            }
        ];
    }

    function test_ink(data: var) {
        const stage = createStage(Theme.IOS, data.dark);
        const chip = createChip(stage, {
            x: 20,
            y: 20
        });
        mouseMove(stage, 470, 270);
        compare(container(chip).ink, null);
        mouseMove(chip, chip.width / 2, chip.height / 2);
        tryCompare(container(chip), "hovered", true);
        const made = ink(chip);
        verify(made);
        compareBox(box(chip.background, made), [0, 0, chip.background.width, chip.background.height], "ink");
        compare(made.stateLayer.hovered, true);
        compare(made.stateLayer.radius, 8);
        compareColor(made.stateLayer.color, data.overlay, "overlay");
        compare(made.stateLayer.hoverOpacity, 0.04);
        compare(made.stateLayer.focusOpacity, 0.12);
        compareColor(made.pressLayer.color, data.highlight, "highlight");
        compareColor(made.pressLayer.rippleColor, data.splash, "splash");
        compare(made.pressLayer.pressedOpacity, 1);
        compare(made.pressLayer.radius, 8);
        // below the foreground side, above the fill and the first side
        verify(made.z > 0);
        verify(container(chip).foregroundSideItem.z > made.z);
        mouseMove(stage, 470, 270);
        tryCompare(container(chip), "hovered", false);
        compare(made.stateLayer.hovered, false);
    }

    // A finger is no hover (flutter 3.47.9: rendering/mouse_tracker.dart:302), and its press
    // makes the ink, which shows it from the first moment. The splash begins where the finger
    // is, also above the container, which cuts it: the chip hands the hit test on to its
    // middle line (chip.dart:1550-1571), and the splash has the pointer's own place
    // (ink_well.dart:1123-1126, 1254-1266; flutter 3.47.9: gestures/tap.dart:722-724).
    function test_press() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            x: 20,
            y: 20
        });
        mouseMove(stage, 470, 270);
        const touch = touchEvent(chip);
        touch.press(0, chip, 30, 2).commit();
        testCase.skipIfActivationLost();
        verify(chip.down);
        const made = ink(chip);
        verify(made);
        verify(!container(chip).hovered);
        compare(made.stateLayer.hovered, false);
        compare(made.pressLayer.pressed, true);
        compare(chip.background.y, 5);
        compare(made.pressLayer.pressX, 30);
        compare(made.pressLayer.pressY, 2 - 5);
        touch.release(0, chip, 30, 2).commit();
        testCase.skipIfActivationLost();
        compare(made.pressLayer.pressed, false);
        compare(chip.checked, true);
        compare(toggles.count, 1);
    }

    // In a chip that is wider than its container the place is seen from the container
    function test_pressInAWideChip() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            x: 20,
            y: 20,
            width: 200
        });
        mouseMove(stage, 470, 270);
        const left = chip.background.x;
        fuzzyCompare(left, (200 - 34 - labelWidth(chip)) / 2, 0.001);
        const touch = touchEvent(chip);
        touch.press(0, chip, 90, 30).commit();
        testCase.skipIfActivationLost();
        verify(chip.down);
        const made = ink(chip);
        verify(made);
        compare(chip.pressX, 90);
        fuzzyCompare(made.pressLayer.pressX, 90 - left, 0.001);
        compare(made.pressLayer.pressY, 30 - 5);
        touch.release(0, chip, 90, 30).commit();
    }

    // A press of the keyboard begins in the middle of the container (ink_well.dart:1257-1262)
    function test_pressOfTheKeyboard() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        chip.forceActiveFocus(Qt.TabFocusReason);
        keyPress(Qt.Key_Space);
        verify(chip.down);
        const made = ink(chip);
        verify(made);
        compare(made.pressLayer.pressed, true);
        compare(made.pressLayer.pressX, chip.background.width / 2);
        compare(made.pressLayer.pressY, chip.background.height / 2);
        keyRelease(Qt.Key_Space);
        compare(chip.checked, true);
    }

    function test_focusInk() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {});
        compare(container(chip).ink, null);
        chip.forceActiveFocus(Qt.TabFocusReason);
        verify(chip.visualFocus);
        const made = ink(chip);
        verify(made);
        compare(made.stateLayer.focused, true);
        compare(made.stateLayer.hovered, false);
    }

    // A selected chip under the press of a pointer has the shadow of the elevation 1 in the
    // scheme's shadow color: the Material's elevation is pressElevation while the chip is
    // tapped (chip.dart:1003-1004, 1386; generated/filter_chip_defaults_m3.g.dart:25-32),
    // and the defaults have no selectedShadowColor, so it is the Material's own
    // (chip.dart:1338-1341, 1387; material.dart:459-460). At rest there is none, and none
    // is made.
    function test_pressShadow_data(): var {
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

    function test_pressShadow(data: var) {
        const stage = createStage(Theme.IOS, data.dark);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, {
            x: 20,
            y: 20,
            checked: true
        });
        const fill = container(chip);
        compare(fill.elevation, 0, "at rest");
        compareColor(fill.shadowColor, colors.shadow, "shadow color");
        compare(fill.shadow, null, "no shadow at rest");
        const touch = touchEvent(chip);
        touch.press(0, chip, 30, 20).commit();
        testCase.skipIfActivationLost();
        verify(chip.down);
        compare(fill.elevation, 1, "pressed");
        const shadow = fill.shadow;
        verify(shadow, "the shadow of the press");
        compareBox(box(fill, shadow), [0, 0, fill.width, fill.height], "shadow");
        compare(shadow.radius, 8);
        verify(shadow.z < 0, "behind the surface");
        // on its way for 75 ms (chip.dart:980, 1389)
        verify(fill.animatedElevation < 1, "in the moment of the press");
        tryCompare(fill, "animatedElevation", 1);
        testCase.skipIfActivationLost();
        compare(shadow.elevation, 1);
        compareColor(shadow.color, colors.shadow, "the shadow's color");
        touch.release(0, chip, 30, 20).commit();
        testCase.skipIfActivationLost();
        compare(chip.checked, false);
        compare(fill.elevation, 0, "released");
        compare(fill.shadowColor.a, 0, "not selected");
        tryCompare(fill, "animatedElevation", 0);
        tryVerify(() => fill.animatedShadowColor.a === 0, 2000);
        compare(fill.shadow, shadow, "the shadow stays");
    }

    // A chip that is not selected has a transparent shadow color
    // (generated/filter_chip_defaults_m3.g.dart:63), so its press shows no shadow, and none
    // is made
    function test_noShadowWhileNotSelected() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            x: 20,
            y: 20,
            checkable: false
        });
        const fill = container(chip);
        compare(fill.elevation, 0);
        compare(fill.shadowColor.a, 0);
        const touch = touchEvent(chip);
        touch.press(0, chip, 30, 20).commit();
        testCase.skipIfActivationLost();
        verify(chip.down);
        compare(fill.elevation, 1, "the elevation of the press");
        tryCompare(fill, "animatedElevation", 1);
        testCase.skipIfActivationLost();
        compare(fill.shadow, null, "no shadow under the press");
        touch.release(0, chip, 30, 20).commit();
        testCase.skipIfActivationLost();
        compare(chip.checked, false);
        tryCompare(fill, "animatedElevation", 0);
        compare(fill.shadow, null, "no shadow after it");
    }

    // The tap that selects a chip: the elevation falls while the shadow color comes, both
    // over the same 75 ms (material.dart:877-887), so there is a shadow on the way
    function test_shadowOfTheTapThatSelects() {
        const stage = createStage(Theme.IOS, false);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, {
            x: 20,
            y: 20
        });
        const fill = container(chip);
        const touch = touchEvent(chip);
        touch.press(0, chip, 30, 20).commit();
        testCase.skipIfActivationLost();
        tryCompare(fill, "animatedElevation", 1);
        testCase.skipIfActivationLost();
        compare(fill.shadow, null);
        touch.release(0, chip, 30, 20).commit();
        testCase.skipIfActivationLost();
        compare(chip.checked, true);
        compare(fill.elevation, 0);
        compareColor(fill.shadowColor, colors.shadow, "selected");
        verify(fill.shadow, "the shadow on the way");
        tryCompare(fill, "animatedElevation", 0);
        tryVerify(() => testCase.sameColor(fill.animatedShadowColor, colors.shadow), 2000);
    }

    // Only a pointer taps: the keyboard activates the InkWell without a tap down
    // (ink_well.dart:921-932), so its press has no elevation
    function test_noShadowUnderAKeyPress() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            checked: true
        });
        const fill = container(chip);
        chip.forceActiveFocus(Qt.TabFocusReason);
        keyPress(Qt.Key_Space);
        verify(chip.down);
        compare(fill.elevation, 0, "a key press");
        compare(fill.shadow, null);
        keyRelease(Qt.Key_Space);
        compare(chip.checked, false);
        compare(fill.elevation, 0);
        compare(fill.shadow, null);
    }

    // A disabled chip cannot be tapped (chip.dart:997-1004), so a selected one, which has
    // the shadow color, never has the elevation
    function test_noShadowWhileDisabled() {
        const stage = createStage(Theme.IOS, false);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, {
            x: 20,
            y: 20,
            checked: true,
            enabled: false
        });
        const fill = container(chip);
        compareColor(fill.shadowColor, colors.shadow, "shadow color");
        const touch = touchEvent(chip);
        touch.press(0, chip, 30, 20).commit();
        compare(fill.elevation, 0);
        compare(fill.shadow, null);
        touch.release(0, chip, 30, 20).commit();
        compare(fill.shadow, null);
    }

    // Right to left the avatar's slot is at the right end and the label to its left
    // (chip.dart:1997-2004)
    function test_mirrored() {
        const stage = createStage(Theme.IOS, false);
        const avatar = createAvatar();
        const chip = createChip(stage, {
            avatar: avatar,
            checked: true
        });
        chip.LayoutMirroring.enabled = true;
        verify(chip.mirrored);
        const label = labelWidth(chip);
        const width = 2 + 16 + 20 + 16 + label;
        fuzzyCompare(chip.width, width, 0.001, "width");
        compareBox(box(chip.background, chip.labelItem), [17, 9, label, 20], "label");
        compareBox(box(chip.background, avatar), [width - 9 - 19, 10, 18, 18], "avatar");
        compareBox(box(chip.background, chip.checkmarkItem), [width - 9 - 20 + 2.5, 11.5, 15, 15], "check mark");
    }

    // The text scale of the Theme: the line, and with it the content, the slot and the check
    // mark, grow (chip.dart:1931-1934, 1861-1862, 2167), and the label's padding goes from 8
    // to 4 at twice the size (generated/filter_chip_defaults_m3.g.dart:111-119). An icon as
    // the avatar keeps its 18.
    function test_textScale_data(): var {
        return [
            {
                tag: "1.5",
                scale: 1.5,
                line: 30,
                labelPadding: 6
            },
            {
                tag: "2",
                scale: 2,
                line: 40,
                labelPadding: 4
            },
            {
                tag: "3",
                scale: 3,
                line: 60,
                labelPadding: 4
            }
        ];
    }

    function test_textScale(data: var) {
        const stage = createStage(Theme.IOS, false);
        stage.Theme.textScale = data.scale;
        const avatar = createAvatar();
        const chip = createChip(stage, {
            avatar: avatar,
            checked: true
        });
        const label = labelWidth(chip);
        compare(labelOf(chip).font.pixelSize, 14 * data.scale);
        compare(labelOf(chip).height, data.line);
        fuzzyCompare(chip.width, 2 + 16 + data.line + 2 * data.labelPadding + label, 0.001, "width");
        compare(chip.height, Math.max(48, data.line + 18));
        compare(chip.background.height, data.line + 18);
        compareBox(box(chip.background, chip.labelItem), [9 + data.line + data.labelPadding, 9, label, data.line], "label");
        compare(avatar.size, 18);
        compareBox(box(chip.background, avatar), [9 + (data.line - 18) / 2, 9 + (data.line - 18) / 2, 18, 18], "avatar");
        compareBox(box(chip.background, chip.checkmarkItem), [9 + data.line / 8, 9 + data.line / 8, data.line * 0.75, data.line * 0.75], "check mark");
        fuzzyCompare(content(chip).checkmarkStrokeWidth, 2 * data.line / 24, 0.0001);
    }

    // The density and the tap target size set on the Theme (docs/decisions/0027): half of
    // the density's vertical adjustment changes the container's height (chip.dart:1947),
    // and the padded tap target is 48 with the whole adjustment (chip.dart:1468-1476)
    function test_densityAndTapTarget_data(): var {
        return [
            {
                tag: "ios, shrink-wrapped",
                platform: Theme.IOS,
                density: "",
                tapTarget: Theme.ShrinkWrap,
                height: 38,
                containerHeight: 38
            },
            {
                tag: "ios, compact",
                platform: Theme.IOS,
                density: "compact",
                tapTarget: Theme.Padded,
                height: 40,
                containerHeight: 34
            },
            {
                tag: "macos, padded",
                platform: Theme.MacOS,
                density: "",
                tapTarget: Theme.Padded,
                height: 40,
                containerHeight: 34
            },
            {
                tag: "macos, standard",
                platform: Theme.MacOS,
                density: "standard",
                tapTarget: Theme.ShrinkWrap,
                height: 38,
                containerHeight: 38
            },
            {
                tag: "ios, comfortable",
                platform: Theme.IOS,
                density: "comfortable",
                tapTarget: Theme.Padded,
                height: 44,
                containerHeight: 36
            }
        ];
    }

    function test_densityAndTapTarget(data: var) {
        const stage = createStage(data.platform, false);
        if (data.density !== "")
            stage.Theme.visualDensity = data.density;
        stage.Theme.tapTargetSize = data.tapTarget;
        const chip = createChip(stage, {});
        compare(chip.height, data.height);
        compareBox(box(chip, chip.background), [0, (data.height - data.containerHeight) / 2, chip.width, data.containerHeight], "container");
        // the line of 20 in the middle of the container
        compare(box(chip.background, chip.labelItem).y, (data.containerHeight - 20) / 2);
    }

    // A chip narrower than the padded tap target is 48 wide, its container in the middle
    // (chip.dart:1473-1482)
    function test_narrowChip() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            text: "A"
        });
        const width = 2 + 16 + 16 + labelWidth(chip);
        verify(width < 48, "the chip is narrower than the tap target: " + width);
        compare(chip.implicitWidth, 48);
        compare(chip.width, 48);
        compareBox(box(chip, chip.background), [(48 - width) / 2, 5, width, 38], "container");
        compareBox(box(chip.background, chip.labelItem), [17, 9, labelWidth(chip), 20], "label");
    }

    // A chip that is given less width than it wants: the container has that width and the
    // label what the paddings leave (chip.dart:1844-1854), cut with an ellipsis. One that is
    // given more keeps the container it wants, in its middle: the Material is in a Center,
    // which hands the width on as the most it may have (chip.dart:1480-1483, 1959; flutter
    // 3.47.9: rendering/shifted_box.dart:484-491).
    function test_givenWidth() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            text: "A label that is far too long for the chip"
        });
        const label = labelOf(chip);
        verify(!label.truncated);
        chip.width = 120;
        compareBox(box(chip, chip.background), [0, 0, 120, 34], "container");
        compareBox(box(chip.background, label), [17, 7, 120 - 34, 20], "label");
        verify(label.truncated);
        compare(label.lineCount, 1);
        fuzzyCompare(chip.implicitWidth, 34 + label.implicitWidth, 0.001, "implicit width");

        const wanted = 34 + label.implicitWidth;
        chip.width = 600;
        compareBox(box(chip, chip.background), [(600 - wanted) / 2, 0, wanted, 34], "wide container");
        compareBox(box(chip.background, label), [17, 7, label.implicitWidth, 20], "wide label");
        verify(!label.truncated);
        fuzzyCompare(chip.implicitWidth, wanted, 0.001, "implicit width, wide");

        // right to left the same, the label at the container's start
        chip.LayoutMirroring.enabled = true;
        compareBox(box(chip, chip.background), [(600 - wanted) / 2, 0, wanted, 34], "wide container, mirrored");
        compareBox(box(chip.background, label), [17, 7, label.implicitWidth, 20], "wide label, mirrored");
    }

    // A width of 200, as a cell of a layout gives it: the container as wide as it wants,
    // with the check mark's slot that opens, always in the middle
    function test_givenWidthSelected() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            width: 200
        });
        const wanted = 34 + labelWidth(chip);
        compare(chip.width, 200);
        compareBox(box(chip, chip.background), [(200 - wanted) / 2, 5, wanted, 38], "container");
        compareBox(box(chip.background, chip.labelItem), [17, 9, labelWidth(chip), 20], "label");
        chip.checked = true;
        waitForRest(chip);
        compare(chip.width, 200);
        compareBox(box(chip, chip.background), [(200 - wanted - 20) / 2, 5, wanted + 20, 38], "selected container");
        compareBox(box(chip.background, chip.labelItem), [37, 9, labelWidth(chip), 20], "selected label");
        compareBox(box(chip.background, chip.checkmarkItem), [11.5, 11.5, 15, 15], "check mark");
    }

    // A chip that is given a height keeps the container's, in its middle (chip.dart:
    // 1480-1483; flutter 3.47.9: rendering/shifted_box.dart:484-491): 56, as a row that
    // fills its height gives it; 40, less than the padded tap target of 48, where the
    // source has 1 above and below the container; and less than the container wants, which
    // is then that high (chip.dart:1959), the content where it was
    function test_givenHeight_data(): var {
        return [
            {
                tag: "ios, 56",
                platform: Theme.IOS,
                height: 56,
                containerTop: 9,
                containerHeight: 38,
                labelTop: 9
            },
            {
                tag: "ios, 40",
                platform: Theme.IOS,
                height: 40,
                containerTop: 1,
                containerHeight: 38,
                labelTop: 9
            },
            {
                tag: "ios, 30",
                platform: Theme.IOS,
                height: 30,
                containerTop: 0,
                containerHeight: 30,
                labelTop: 9
            },
            {
                tag: "macos, 56",
                platform: Theme.MacOS,
                height: 56,
                containerTop: 11,
                containerHeight: 34,
                labelTop: 7
            }
        ];
    }

    function test_givenHeight(data: var) {
        const stage = createStage(data.platform, false);
        const chip = createChip(stage, {
            height: data.height,
            deletable: true
        });
        const label = labelWidth(chip);
        const width = 2 + 16 + 16 + label + 20;
        compare(chip.height, data.height);
        fuzzyCompare(chip.width, width, 0.001, "width");
        compareBox(box(chip, chip.background), [0, data.containerTop, width, data.containerHeight], "container");
        compareBox(box(chip.background, chip.labelItem), [17, data.labelTop, label, 20], "label");
        compareBox(box(chip.background, deleteIconOf(chip)), [label + 26, data.labelTop + 1, 18, 18], "delete icon");
        // the delete button is as high as the chip
        compareBox(box(chip, deleteButtonOf(chip)), [width - 37, 0, 36, data.height], "delete button");
    }

    // A chip narrower than the padded tap target that is given a width between the one it
    // wants and the 48: the container as it wants to be, in the middle; and given less than
    // it wants, the container that wide and the label cut
    function test_narrowChipGivenWidth() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            text: "A"
        });
        const label = labelOf(chip);
        const wanted = 2 + 16 + 16 + label.implicitWidth;
        verify(wanted < 44, "the chip is narrower than the tap target: " + wanted);
        chip.width = 44;
        compareBox(box(chip, chip.background), [(44 - wanted) / 2, 5, wanted, 38], "container");
        compareBox(box(chip.background, label), [17, 9, label.implicitWidth, 20], "label");
        verify(!label.truncated);
        compare(content(chip).availableWidth, Number.POSITIVE_INFINITY);

        chip.width = wanted - 4;
        compareBox(box(chip, chip.background), [0, 5, wanted - 4, 38], "narrow container");
        compareBox(box(chip.background, label), [17, 9, label.implicitWidth - 4, 20], "narrow label");
        compare(chip.implicitWidth, 48);
    }

    // A chip that follows the width it wants gives its label all of it at every moment,
    // also while a slot opens and the width it wants is ahead of the width it has: the label
    // is not cut and laid out again within one change
    function test_labelKeepsItsRoomWhileASlotOpens_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                text: "Albums"
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                text: "Albums"
            },
            {
                tag: "narrower than the tap target",
                platform: Theme.IOS,
                text: "A"
            }
        ];
    }

    function test_labelKeepsItsRoomWhileASlotOpens(data: var) {
        const stage = createStage(data.platform, false);
        const chip = createChip(stage, {
            text: data.text
        });
        truncations.target = labelOf(chip);
        truncations.clear();
        rooms.target = content(chip);
        rooms.clear();
        labelWidths.target = labelOf(chip);
        labelWidths.clear();
        chip.checked = true;
        waitForRest(chip);
        chip.deletable = true;
        waitForRest(chip);
        chip.avatar = createAvatar();
        chip.checked = false;
        waitForRest(chip);
        chip.avatar = null;
        chip.deletable = false;
        waitForRest(chip);
        compare(truncations.count, 0, "the label was cut");
        compare(rooms.count, 0, "the width the container may have changed");
        compare(labelWidths.count, 0, "the label's width changed");
        verify(!labelOf(chip).truncated);
    }

    // The four paddings are the source's padding: the content is at least 32 high less the
    // vertical ones (chip.dart:1931-1934)
    function test_paddings() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            leftPadding: 4,
            topPadding: 4,
            rightPadding: 12,
            bottomPadding: 2,
            checked: true
        });
        const label = labelWidth(chip);
        fuzzyCompare(chip.width, 2 + 16 + 26 + 16 + label, 0.001, "width");
        // 26, 6 of padding, 2 of the side, less 4 of the density
        compare(chip.height, 30);
        compareBox(box(chip.background, chip.labelItem), [5 + 26 + 8, 6, label, 20], "label");
        compareBox(box(chip.background, chip.checkmarkItem), [5 + 3.25, 3 + 3.25, 19.5, 19.5], "check mark");
    }

    // One line, cut with an ellipsis where the source fades it out (chip.dart:1426-1430)
    function test_labelIsOneLine() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        const label = labelOf(chip);
        compare(label.maximumLineCount, 1);
        compare(label.wrapMode, Text.NoWrap);
        compare(label.elide, Text.ElideRight);
        compare(label.textFormat, Text.PlainText);
    }

    // A chip that cannot be toggled by the user: checkable false, the plain button of Qt
    function test_notCheckable() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            checkable: false
        });
        mouseClick(chip);
        compare(chip.checked, false);
        compare(clicks.count, 1);
        compare(toggles.count, 0);
    }

    // delete.enabled.*.light.json: the container 102.561 wide with the label of 48.561, 20
    // more than without the delete icon (chip.dart:1875-1882), the label where it was, and
    // the icon of 18 (filter_chip.dart:261) in the middle of its slot after the label's
    // padding: 74.56 from the container's left, 10 from its top, 8 on macos
    function test_deletable_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 48,
                containerTop: 5,
                containerHeight: 38,
                labelTop: 9
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 34,
                containerTop: 0,
                containerHeight: 34,
                labelTop: 7
            }
        ];
    }

    function test_deletable(data: var) {
        const stage = createStage(data.platform, false);
        const chip = createChip(stage, {
            deletable: true
        });
        // there at once, as the chip is made with it (chip.dart:1030)
        verify(isAtRest(chip));
        const label = labelWidth(chip);
        const width = 1 + 8 + 8 + label + 8 + 20 + 8 + 1;
        fuzzyCompare(chip.implicitWidth, width, 0.001, "implicit width");
        fuzzyCompare(chip.width, width, 0.001, "width");
        compare(chip.height, data.height);
        compareBox(box(chip, chip.background), [0, data.containerTop, width, data.containerHeight], "container");
        compareBox(box(chip.background, chip.labelItem), [17, data.labelTop, label, 20], "label");
        const icon = deleteIconOf(chip);
        compare(icon.name, "clear");
        compare(icon.size, 18);
        compare(icon.opacity, 1);
        compareBox(box(chip.background, icon), [label + 26, data.labelTop + 1, 18, 18], "delete icon");
        // the reference's place: the icon at 103.28 in a scene whose container is at 28.72,
        // after its label of 48.561, where Qt's is label wide
        fuzzyCompare(box(chip.background, icon).x - label, 103.28 - 28.72 - 48.561, 0.0015, "the reference's delete icon");
        // the strip of the delete button: the last 28 inside the padding and the padding,
        // as high as the chip (chip.dart:1550-1571, 2403-2411)
        compareBox(box(chip, deleteButtonOf(chip)), [width - 37, 0, 36, data.height], "delete button");
    }

    // deleteIconColor (generated/filter_chip_defaults_m3.g.dart:76-80), the disabled one
    // through the layer of 0x61 of 0xff (chip.dart:41, 2225-2249)
    function test_deleteIconColors_data(): var {
        return testCase.test_colors_data();
    }

    function test_deleteIconColors(data: var) {
        const stage = createStage(Theme.IOS, data.dark);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, {
            deletable: true
        });
        const icon = deleteIconOf(chip);
        compareColor(icon.color, colors.onSurfaceVariant, "enabled");
        compare(icon.parent.opacity, 1);
        chip.checked = true;
        compareColor(icon.color, colors.onSecondaryContainer, "selected");
        chip.enabled = false;
        waitForRest(chip);
        compareColor(icon.color, colors.onSurface, "disabled and selected");
        fuzzyCompare(icon.parent.opacity, 0x61 / 0xff, 0.0001, "the layer, disabled");
        compare(icon.opacity, 1);
        chip.checked = false;
        compareColor(icon.color, colors.onSurface, "disabled");
    }

    // deleteIcon is the name of the icon
    function test_deleteIconName() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            deletable: true,
            deleteIcon: "cancel"
        });
        const icon = deleteIconOf(chip);
        compare(icon.name, "cancel");
        compare(icon.size, 18);
        chip.deleteIcon = "close";
        compare(icon.name, "close");
    }

    // A chip that becomes one that can be deleted, and back (chip.dart:1229-1237): the icon
    // and the button are there at once, the icon goes when its slot has closed
    // (chip.dart:1790)
    function test_deletableChanges() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {});
        const width = chip.width;
        chip.deletable = true;
        verify(chip.deleteIconItem);
        verify(chip.deleteButtonItem);
        verify(!isAtRest(chip));
        waitForRest(chip);
        fuzzyCompare(chip.width, width + 20, 0.001, "width");
        compare(deleteIconOf(chip).opacity, 1);

        chip.deletable = false;
        compare(chip.deleteButtonItem, null);
        verify(chip.deleteIconItem);
        tryVerify(() => testCase.hasNoDeleteIcon(chip), 2000);
        waitForRest(chip);
        fuzzyCompare(chip.width, width, 0.001, "width, back");
        mouseClick(chip, chip.width - 10, chip.height / 2);
        compare(deletes.count, 0);
        compare(toggles.count, 1);
    }

    // A tap in the strip at the chip's end deletes, at any height, and neither toggles nor
    // clicks the chip; beside it the chip is tapped (chip.dart:1886-1909, 2377-2414). The
    // strip ends where the render object does, 1 before the container's end
    // (ink_decoration.dart:263-270).
    function test_deleted() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            deletable: true
        });
        const icon = box(chip, deleteIconOf(chip));
        mouseClick(chip, icon.x + 9, icon.y + 9);
        compare(deletes.count, 1);
        compare(toggles.count, 0);
        compare(clicks.count, 0);
        compare(chip.checked, false);
        // above and below the container, and at both ends of the strip
        mouseClick(chip, icon.x + 9, 1);
        compare(deletes.count, 2);
        mouseClick(chip, icon.x + 9, 47);
        compare(deletes.count, 3);
        mouseClick(chip, chip.width - 36.5, 24);
        compare(deletes.count, 4);
        mouseClick(chip, chip.width - 1.5, 24);
        compare(deletes.count, 5);
        compare(toggles.count, 0);
        compare(clicks.count, 0);

        // before the strip, and in the room of the side after it
        mouseClick(chip, chip.width - 38, 24);
        compare(deletes.count, 5);
        compare(toggles.count, 1);
        mouseClick(chip, chip.width - 0.5, 24);
        compare(deletes.count, 5);
        compare(toggles.count, 2);
        compare(clicks.count, 2);
        // a click gives the delete button no focus
        verify(!deleteButtonOf(chip).activeFocus);
        // the chip is still there: what a deletion does is the app's
        verify(chip.visible);
    }

    // A finger: the press is the delete button's, the chip is not pressed and shows none
    // (ink_well.dart:1205-1210)
    function test_deleteByTouch() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            deletable: true,
            x: 20,
            y: 20
        });
        mouseMove(stage, 470, 270);
        const icon = box(chip, deleteIconOf(chip));
        const touch = touchEvent(chip);
        touch.press(0, chip, icon.x + 9, 3).commit();
        testCase.skipIfActivationLost();
        verify(deleteButtonOf(chip).down);
        verify(!chip.down);
        verify(!chip.pressed);
        compare(container(chip).ink, null);
        // the tap down, 100 ms later (flutter 3.47.9: gestures/tap.dart:212)
        verify(!isInkDown(chip));
        tryVerify(() => testCase.isInkDown(chip), 2000);
        testCase.skipIfActivationLost();
        const made = deleteInk(chip);
        verify(made);
        compare(made.pressLayer.pressed, true);
        compare(made.splashLayer.pressed, true);
        compare(made.stateLayer.hovered, false);
        compare(container(chip).ink, null);
        touch.release(0, chip, icon.x + 9, 3).commit();
        testCase.skipIfActivationLost();
        compare(made.pressLayer.pressed, false);
        compare(deletes.count, 1);
        compare(toggles.count, 0);
        compare(clicks.count, 0);
    }

    // Right to left the delete icon is at the left end and its strip the first 28 inside the
    // padding with the padding before them (chip.dart:2005-2016, 2412)
    function test_deleteMirrored() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            deletable: true
        });
        chip.LayoutMirroring.enabled = true;
        verify(chip.mirrored);
        const label = labelWidth(chip);
        const width = 2 + 16 + 20 + 16 + label;
        fuzzyCompare(chip.width, width, 0.001, "width");
        compareBox(box(chip.background, deleteIconOf(chip)), [10, 10, 18, 18], "delete icon");
        compareBox(box(chip.background, chip.labelItem), [9 + 20 + 8, 9, label, 20], "label");
        compareBox(box(chip, deleteButtonOf(chip)), [1, 0, 36, 48], "delete button");
        mouseClick(chip, 19, 24);
        compare(deletes.count, 1);
        compare(toggles.count, 0);
        mouseClick(chip, 38, 24);
        compare(deletes.count, 1);
        compare(toggles.count, 1);
    }

    // A small chip keeps more than half of the width inside its padding for its own tap
    // (chip.dart:2401-2404)
    function test_deleteOfANarrowChip() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            text: "A",
            deletable: true
        });
        const inside = labelWidth(chip) + 16 + 20;
        verify(inside < 56, "narrow: " + inside);
        fuzzyCompare(chip.width, 2 + 16 + inside, 0.001);
        const share = 0.499 * inside;
        compareBox(box(chip, deleteButtonOf(chip)), [chip.width - 9 - share, 0, share + 8, 34], "delete button");
        // the middle is the chip's, by a hair, and a whole pixel before the strip
        verify(chip.width / 2 < chip.width - 9 - share);
        mouseClick(chip, chip.width - 9 - share - 1, 17);
        compare(deletes.count, 0);
        compare(toggles.count, 1);
        mouseClick(chip, chip.width - 9 - share + 1, 17);
        compare(deletes.count, 1);
        compare(toggles.count, 1);
    }

    // A chip that is given more width than it wants: the container keeps its width, in the
    // middle (chip.dart:1480-1483), and the delete button is at the end of the container
    // (chip.dart:1894), not of the chip
    function test_deleteOfAWideChip() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            deletable: true
        });
        const label = labelWidth(chip);
        const wanted = 2 + 16 + 16 + label + 20;
        chip.width = 300;
        const left = (300 - wanted) / 2;
        compareBox(box(chip, chip.background), [left, 0, wanted, 34], "container");
        compareBox(box(chip.background, deleteIconOf(chip)), [label + 26, 8, 18, 18], "delete icon");
        compareBox(box(chip, deleteButtonOf(chip)), [left + wanted - 37, 0, 36, 34], "delete button");
        mouseClick(chip, left + label + 35, 17);
        compare(deletes.count, 1);
        compare(toggles.count, 0);
        // before the strip the chip is tapped
        mouseClick(chip, left + wanted - 39, 17);
        compare(deletes.count, 1);
        compare(toggles.count, 1);
        // beside the container nothing is deleted
        mouseClick(chip, 280, 17);
        compare(deletes.count, 1);

        // right to left the strip is at the container's left end
        chip.LayoutMirroring.enabled = true;
        compareBox(box(chip, chip.background), [left, 0, wanted, 34], "container, mirrored");
        compareBox(box(chip, deleteButtonOf(chip)), [left + 1, 0, 36, 34], "delete button, mirrored");
        compareBox(box(chip.background, deleteIconOf(chip)), [10, 8, 18, 18], "delete icon, mirrored");
    }

    // The text scale: the slot grows with the line, the icon keeps its 18
    // (chip.dart:1875-1877; filter_chip.dart:261), and the strip is min(labelPadding + slot,
    // 24 + slot / 2) and the padding (chip.dart:2405-2408)
    function test_deleteTextScale_data(): var {
        return [
            {
                tag: "1.5",
                scale: 1.5,
                line: 30,
                labelPadding: 6,
                share: 36
            },
            {
                tag: "3",
                scale: 3,
                line: 60,
                labelPadding: 4,
                share: 54
            }
        ];
    }

    function test_deleteTextScale(data: var) {
        const stage = createStage(Theme.IOS, false);
        stage.Theme.textScale = data.scale;
        const chip = createChip(stage, {
            deletable: true
        });
        const label = labelWidth(chip);
        const width = 2 + 16 + 2 * data.labelPadding + label + data.line;
        fuzzyCompare(chip.width, width, 0.001, "width");
        const icon = deleteIconOf(chip);
        compare(icon.size, 18);
        compareBox(box(chip.background, icon), [width - 9 - data.line / 2 - 9, 9 + (data.line - 18) / 2, 18, 18], "delete icon");
        compareBox(box(chip, deleteButtonOf(chip)), [width - 9 - data.share, 0, data.share + 8, chip.height], "delete button");
    }

    // A disabled chip keeps its delete icon and cannot be deleted (chip.dart:1297), and its
    // delete button has no tooltip (chip.dart:1290) but keeps its name
    function test_deleteOfADisabledChip() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            deletable: true,
            enabled: false
        });
        const icon = box(chip, deleteIconOf(chip));
        verify(!deleteButtonOf(chip).enabled);
        mouseClick(chip, icon.x + 9, icon.y + 9);
        compare(deletes.count, 0);
        compare(toggles.count, 0);
        compare(clicks.count, 0);
        deleteButtonOf(chip).forceActiveFocus(Qt.TabFocusReason);
        verify(!deleteButtonOf(chip).activeFocus);
        moveFromWitness(createWitness(stage), chip, icon.x + 9, icon.y + 9);
        compare(container(chip).ink, null);
        compare(container(chip).deleteInk, null);

        const button = deleteButtonOf(chip);
        const holder = tooltipHolderOf(button);
        compare(holder.message, "", "no tooltip while disabled");
        compare(holder.watchers, null);
        compare(holder.tooltip, null);
        compare(button.Accessible.name, "Delete");
        chip.enabled = true;
        compare(holder.message, "Delete");
        verify(holder.watchers);
        chip.enabled = false;
        compare(holder.message, "", "no tooltip when disabled again");
        compare(button.Accessible.name, "Delete");
    }

    // The delete button is a focus stop of its own after the chip, for the keyboard
    // (chip.dart:1291-1297); Space, Return and Enter delete there and do not toggle the
    // chip, and on the chip they toggle and do not delete
    function test_deleteKeyboard() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            deletable: true
        });
        const next = createChip(stage, {
            x: 240
        });
        toggles.target = chip;
        clicks.target = chip;
        deletes.target = chip;
        const button = deleteButtonOf(chip);
        compare(button.focusPolicy, Qt.TabFocus);
        // the chain follows the system's setting, as in test_tabReachesTheChip
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls) {
            compare(chip.nextItemInFocusChain(true), button);
            compare(button.nextItemInFocusChain(true), next);
            compare(button.nextItemInFocusChain(false), chip);
        }

        chip.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        compare(toggles.count, 1);
        compare(deletes.count, 0);
        tabTo(button);
        verify(button.activeFocus);
        verify(button.visualFocus);
        verify(!chip.visualFocus);
        keyClick(Qt.Key_Space);
        compare(deletes.count, 1);
        keyClick(Qt.Key_Return);
        compare(deletes.count, 2);
        keyClick(Qt.Key_Enter);
        compare(deletes.count, 3);
        compare(toggles.count, 1);
        compare(clicks.count, 1);
        compare(chip.checked, true);
    }

    // The ink of the delete button (chip.dart:1291-1297): the theme's colors, as the chip's;
    // the highlights in the circle of the icon's box, 18 (customBorder, chip.dart:1296;
    // ink_highlight.dart:103-107); the splash with a radius of 0.45 of 32 around the icon's
    // middle, not held in that box (chip.dart:1293-1295). The chip stays hovered while the
    // mouse is on its delete button.
    function test_deleteInk_data(): var {
        return testCase.test_ink_data();
    }

    function test_deleteInk(data: var) {
        const stage = createStage(Theme.IOS, data.dark);
        const chip = createChip(stage, {
            deletable: true,
            x: 20,
            y: 20
        });
        mouseMove(stage, 470, 270);
        compare(container(chip).deleteInk, null);
        mouseMove(chip, chip.width / 3, chip.height / 2);
        tryCompare(container(chip), "hovered", true);
        // on the chip only
        compare(container(chip).deleteInk, null);
        verify(!deleteButtonOf(chip).mouseOver);

        const icon = box(chip.background, deleteIconOf(chip));
        mouseMove(chip.background, icon.x + 9, icon.y + 9);
        tryCompare(deleteButtonOf(chip), "mouseOver", true);
        compare(container(chip).hovered, true);
        compare(ink(chip).stateLayer.hovered, true);
        const made = deleteInk(chip);
        verify(made);
        compareBox(box(chip.background, made), [0, 0, chip.background.width, chip.background.height], "ink");
        // as the chip's ink: over the fill, below the Material's side
        verify(made.z > 0);
        verify(container(chip).foregroundSideItem.z > made.z);

        compareBox(box(chip.background, made.stateLayer), [icon.x, icon.y, 18, 18], "state layer");
        compare(made.stateLayer.radius, 9);
        compare(made.stateLayer.hovered, true);
        compare(made.stateLayer.focused, false);
        compareColor(made.stateLayer.color, data.overlay, "overlay");
        compare(made.stateLayer.hoverOpacity, 0.04);
        compare(made.stateLayer.focusOpacity, 0.12);

        compareBox(box(chip.background, made.pressLayer), [icon.x, icon.y, 18, 18], "press layer");
        compare(made.pressLayer.radius, 9);
        compareColor(made.pressLayer.color, data.highlight, "highlight");
        compare(made.pressLayer.rippleColor.a, 0, "no splash in the circle");
        compare(made.pressLayer.pressedOpacity, 1);
        compare(made.pressLayer.pressed, false);

        compareBox(box(chip.background, made.splashLayer), [0, 0, chip.background.width, chip.background.height], "splash layer");
        compare(made.splashLayer.radius, 8);
        compare(made.splashLayer.color.a, 0, "no highlight in the container");
        compareColor(made.splashLayer.rippleColor, data.splash, "splash");
        compare(made.splashLayer.pressedOpacity, 1);
        const ripple = made.splashLayer.rippleRect;
        fuzzyCompare(ripple.x + ripple.width / 2, icon.x + 9, 0.001);
        fuzzyCompare(ripple.y + ripple.height / 2, icon.y + 9, 0.001);
        // the target radius of the splash is half of the box's diagonal (ink/StateLayer.qml)
        fuzzyCompare(Math.hypot(ripple.width, ripple.height) / 2, 32 * 0.45, 0.0001);

        mouseMove(chip, chip.width / 3, chip.height / 2);
        tryCompare(deleteButtonOf(chip), "mouseOver", false);
        compare(made.stateLayer.hovered, false);
        compare(container(chip).hovered, true);
    }

    // The splash of the delete button begins where the pointer is, seen from the container,
    // also above it, and moves to the icon's middle: the chip hands the hit test on to that
    // middle (chip.dart:1900-1908), and the splash has the pointer's own place
    // (ink_well.dart:1123-1126, 1254-1266; ink_ripple.dart:239-244). A press of the keyboard
    // begins in the icon's middle (ink_well.dart:1257-1262).
    function test_deleteSplashBeginsAtThePointer() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            deletable: true,
            x: 20,
            y: 20
        });
        mouseMove(stage, 470, 270);
        const icon = box(chip.background, deleteIconOf(chip));
        compare(chip.background.y, 5);
        const touch = touchEvent(chip);
        // a finger is at whole pixels
        const end = Math.floor(chip.width);
        touch.press(0, chip, end - 6, 2).commit();
        testCase.skipIfActivationLost();
        tryVerify(() => testCase.isInkDown(chip), 2000);
        testCase.skipIfActivationLost();
        const made = deleteInk(chip);
        verify(made);
        compare(made.splashLayer.pressed, true);
        fuzzyCompare(made.splashLayer.pressX, end - 6, 0.001);
        fuzzyCompare(made.splashLayer.pressY, 2 - 5, 0.001);
        // towards the icon's middle
        const ripple = made.splashLayer.rippleRect;
        fuzzyCompare(ripple.x + ripple.width / 2, icon.x + 9, 0.001);
        fuzzyCompare(ripple.y + ripple.height / 2, icon.y + 9, 0.001);
        touch.release(0, chip, end - 6, 2).commit();
        testCase.skipIfActivationLost();
        compare(deletes.count, 1);

        // a tap that is lifted before the deadline has its place too
        touch.press(0, chip, end - 20, 40).commit();
        touch.release(0, chip, end - 20, 40).commit();
        testCase.skipIfActivationLost();
        fuzzyCompare(made.splashLayer.pressX, end - 20, 0.001);
        fuzzyCompare(made.splashLayer.pressY, 40 - 5, 0.001);
        compare(deletes.count, 2);

        // the keyboard
        const button = deleteButtonOf(chip);
        button.forceActiveFocus(Qt.TabFocusReason);
        keyPress(Qt.Key_Space);
        verify(isInkDown(chip));
        fuzzyCompare(made.splashLayer.pressX, icon.x + 9, 0.001);
        fuzzyCompare(made.splashLayer.pressY, icon.y + 9, 0.001);
        keyRelease(Qt.Key_Space);
        compare(deletes.count, 3);
    }

    // The focus of the delete button is shown in its circle and by the chip around it, whose
    // InkWell has the focus of all that is in it (ink_well.dart:1194-1203;
    // delete_button.focused.*.png)
    function test_deleteFocusInk() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            deletable: true
        });
        const button = deleteButtonOf(chip);
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        verify(!chip.visualFocus);
        const made = deleteInk(chip);
        verify(made);
        compare(made.stateLayer.focused, true);
        compare(made.stateLayer.hovered, false);
        verify(ink(chip));
        compare(ink(chip).stateLayer.focused, true);
        // on the chip itself: the chip only
        chip.forceActiveFocus(Qt.TabFocusReason);
        compare(made.stateLayer.focused, false);
        compare(ink(chip).stateLayer.focused, true);
    }

    // The ink of a delete button goes with the button, and a later one has its own
    function test_deleteInkGoesWithTheButton() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            deletable: true
        });
        deleteButtonOf(chip).forceActiveFocus(Qt.TabFocusReason);
        verify(deleteInk(chip));
        chip.deletable = false;
        compare(container(chip).deleteInk, null);
        compare(container(chip).deleteButton, null);
        waitForRest(chip);
        chip.deletable = true;
        compare(container(chip).deleteInk, null);
        deleteButtonOf(chip).forceActiveFocus(Qt.TabFocusReason);
        verify(deleteInk(chip));
        compare(deleteInk(chip).stateLayer.focused, true);
    }

    // The message of the delete button's tooltip is its name for assistive technology
    function test_deleteButtonTooltipMessage() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, {
            deletable: true
        });
        const button = deleteButtonOf(chip);
        compare(button.tooltip, "Delete");
        chip.deleteButtonTooltipMessage = "Remove the filter";
        compare(button.tooltip, "Remove the filter");
    }

    // A chip without a text has no label and no room for one (RawChip.qml): its container
    // is a square as high as the source's container (chip.dart:1931-1934, 1947-1956), in the
    // middle of the padded tap target (chip.dart:1468-1483), with the avatar in its middle,
    // left to right and right to left, at the text scales of test_textScale. Selected it is
    // no wider: the check mark is drawn over the avatar on its scrim, in the middle too.
    function test_withoutText_data(): var {
        const rows = [];
        const platforms = [
            {
                name: "ios",
                platform: Theme.IOS,
                scales: [1, 1.5, 2, 3],
                densityAdjustment: 0,
                tapTarget: 48
            },
            {
                name: "macos",
                platform: Theme.MacOS,
                scales: [1, 2],
                densityAdjustment: -4,
                tapTarget: 0
            }
        ];
        for (const platform of platforms) {
            for (const scale of platform.scales) {
                for (const mirrored of [false, true]) {
                    rows.push({
                        tag: platform.name + ", " + scale + (mirrored ? ", rtl" : ", ltr"),
                        platform: platform.platform,
                        scale: scale,
                        mirrored: mirrored,
                        densityAdjustment: platform.densityAdjustment,
                        tapTarget: platform.tapTarget
                    });
                }
            }
        }
        return rows;
    }

    function test_withoutText(data: var) {
        const stage = createStage(data.platform, false);
        stage.Theme.textScale = data.scale;
        const avatar = createAvatar();
        const chip = createChip(stage, {
            text: "",
            avatar: avatar
        });
        chip.LayoutMirroring.enabled = data.mirrored;
        compare(chip.mirrored, data.mirrored);
        const line = 20 * data.scale;
        const side = line + 18 + data.densityAdjustment;
        const size = Math.max(side, data.tapTarget);
        compare(chip.implicitWidth, size);
        compare(chip.width, size);
        compare(chip.height, size);
        compareBox(box(chip, chip.background), [(size - side) / 2, (size - side) / 2, side, side], "container");
        compare(avatar.size, 18);
        compareBox(box(chip.background, avatar), [(side - 18) / 2, (side - 18) / 2, 18, 18], "avatar");
        compare(labelOf(chip).width, 0);

        chip.checked = true;
        waitForRest(chip);
        compare(chip.width, size);
        compareBox(box(chip, chip.background), [(size - side) / 2, (size - side) / 2, side, side], "selected container");
        compareBox(box(chip.background, avatar), [(side - 18) / 2, (side - 18) / 2, 18, 18], "selected avatar");
        const mark = line * 0.75;
        compareBox(box(chip.background, chip.checkmarkItem), [(side - mark) / 2, (side - mark) / 2, mark, mark], "check mark");
        const scrim = content(chip).scrimItem as Rectangle;
        verify(scrim);
        compareBox(box(chip.background, scrim), [(side - line) / 2, (side - line) / 2, line, line], "scrim");
    }

    // Without an avatar the square stays empty, and a selected chip shows the check mark in
    // its middle, where the source's grows by the check mark's room (chip.dart:1864-1868)
    function test_withoutTextCheckmark_data(): var {
        return [
            {
                tag: "ltr",
                mirrored: false
            },
            {
                tag: "rtl",
                mirrored: true
            }
        ];
    }

    function test_withoutTextCheckmark(data: var) {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, {
            text: ""
        });
        chip.LayoutMirroring.enabled = data.mirrored;
        compare(chip.width, 48);
        compareBox(box(chip, chip.background), [5, 5, 38, 38], "container");
        compare(chip.checkmarkItem, null);
        chip.checked = true;
        // no wider while the check mark's slot opens
        wait(50);
        compare(chip.background.width, 38, "while the slot opens");
        waitForRest(chip);
        compareBox(box(chip, chip.background), [5, 5, 38, 38], "selected container");
        compareBox(box(chip.background, chip.checkmarkItem), [11.5, 11.5, 15, 15], "check mark");
    }

    // The ink is the square's, and the control around it, the tap target, takes the press
    function test_withoutTextInk() {
        const stage = createStage(Theme.IOS, false);
        const avatar = createAvatar();
        const chip = createChip(stage, {
            x: 20,
            y: 20,
            text: "",
            avatar: avatar
        });
        mouseMove(stage, 470, 270);
        mouseMove(chip, chip.width / 2, chip.height / 2);
        tryCompare(container(chip), "hovered", true);
        const made = ink(chip);
        verify(made);
        compareBox(box(chip, made), [5, 5, 38, 38], "ink");
        compare(made.stateLayer.radius, 8);
        compare(made.stateLayer.hovered, true);
        mouseMove(stage, 470, 270);
        tryCompare(container(chip), "hovered", false);

        chip.forceActiveFocus(Qt.TabFocusReason);
        verify(chip.visualFocus);
        compare(made.stateLayer.focused, true);
        compareBox(box(chip, made.stateLayer), [5, 5, 38, 38], "focus");

        mouseClick(chip, chip.width / 2, chip.height / 2);
        testCase.skipIfActivationLost();
        compare(chip.checked, true);
        compare(toggles.count, 1);
    }

    // Less width than the square: the container has that width, the avatar stays in its
    // middle, left to right and right to left
    function test_withoutTextGivenWidth_data(): var {
        return [
            {
                tag: "ltr",
                mirrored: false
            },
            {
                tag: "rtl",
                mirrored: true
            }
        ];
    }

    function test_withoutTextGivenWidth(data: var) {
        const stage = createStage(Theme.IOS, false);
        const avatar = createAvatar();
        const chip = createChip(stage, {
            text: "",
            avatar: avatar,
            width: 32
        });
        chip.LayoutMirroring.enabled = data.mirrored;
        compareBox(box(chip, chip.background), [0, 5, 32, 38], "container");
        compareBox(box(chip.background, avatar), [7, 10, 18, 18], "avatar");
    }

    // A chip without a text that can be deleted is no square: the avatar and the delete icon
    // side by side between the paddings, without the label's room (chip.dart:1993-2059)
    function test_withoutTextDeletable_data(): var {
        return [
            {
                tag: "ltr",
                mirrored: false,
                avatarX: 10,
                iconX: 30
            },
            {
                tag: "rtl",
                mirrored: true,
                avatarX: 30,
                iconX: 10
            }
        ];
    }

    function test_withoutTextDeletable(data: var) {
        const stage = createStage(Theme.IOS, false);
        const avatar = createAvatar();
        const chip = createChip(stage, {
            text: "",
            avatar: avatar,
            deletable: true
        });
        chip.LayoutMirroring.enabled = data.mirrored;
        compare(chip.width, 58);
        compareBox(box(chip, chip.background), [0, 5, 58, 38], "container");
        compareBox(box(chip.background, avatar), [data.avatarX, 10, 18, 18], "avatar");
        const icon = deleteIconOf(chip);
        compareBox(box(chip.background, icon), [data.iconX, 10, 18, 18], "delete icon");
        mouseClick(chip, box(chip, icon).x + 9, chip.height / 2);
        testCase.skipIfActivationLost();
        compare(deletes.count, 1);
        compare(toggles.count, 0);
    }

    FontLoader {
        id: regular

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
        id: medium

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Medium.ttf")
    }

    SignalSpy {
        id: toggles

        signalName: "toggled"
    }

    SignalSpy {
        id: clicks

        signalName: "clicked"
    }

    SignalSpy {
        id: deletes

        signalName: "deleted"
    }

    SignalSpy {
        id: truncations

        signalName: "truncatedChanged"
    }

    SignalSpy {
        id: rooms

        signalName: "availableWidthChanged"
    }

    SignalSpy {
        id: labelWidths

        signalName: "widthChanged"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: chipComponent

        FilterChip {
            text: "Albums"
        }
    }

    Component {
        id: avatarComponent

        Icon {
            name: "album"
        }
    }

    Component {
        id: squareComponent

        Rectangle {
            width: 12
            height: 12
            color: "#336699"
        }
    }

    name: "FilterChip"
    when: windowShown
}
