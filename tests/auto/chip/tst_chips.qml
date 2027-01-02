// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// Chip, ActionChip, ChoiceChip and InputChip, and the elevated form of a FilterChip: what a
// type takes and what not, its colors and its elevation for every state against the defaults
// of the source (generated/chip_defaults_m3.g.dart, generated/action_chip_defaults_m3.g.dart,
// choice_chip.dart:281-396, generated/input_chip_defaults_m3.g.dart,
// generated/filter_chip_defaults_m3.g.dart), the shadow at rest and under a press, the mouse,
// the finger and the keyboard, the chip that takes no tap and its delete button, and the
// tooltips. What all chips share is in tst_filterchip.qml; what assistive technology is told
// is in tst_chipsaccessible.cpp.
//
// The label is set in Roboto, the family of the reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // As in tst_filterchip.qml: a press in a real window is given up when another application
    // becomes active meanwhile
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

    function componentOf(type: string): Component {
        switch (type) {
        case "Chip":
            return plainComponent;
        case "ActionChip":
            return actionComponent;
        case "ChoiceChip":
            return choiceComponent;
        case "FilterChip":
            return filterComponent;
        default:
            return inputComponent;
        }
    }

    // A chip "Albums" of a type, as the reference has it
    function createChip(stage: Item, type: string, properties: var): RawChip {
        const chip = createTemporaryObject(testCase.componentOf(type), stage, properties) as RawChip;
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

    function container(chip: RawChip): ChipContainer {
        const item = chip.background as ChipContainer;
        verify(item, "container");
        return item;
    }

    function content(chip: RawChip): ChipContent {
        const item = chip.contentItem as ChipContent;
        verify(item, "content");
        return item;
    }

    function labelOf(chip: RawChip): Text {
        return chip.labelItem as Text;
    }

    function deleteIconOf(chip: RawChip): Icon {
        const icon = chip.deleteIconItem as Icon;
        verify(icon, "delete icon");
        return icon;
    }

    function deleteButtonOf(chip: RawChip): ChipDeleteButton {
        const button = chip.deleteButtonItem as ChipDeleteButton;
        verify(button, "delete button");
        return button;
    }

    // The message of the chip's tooltip as it is shown; empty: none
    function shownTooltip(chip: RawChip): string {
        for (let i = 0; i < chip.data.length; ++i) {
            const holder = chip.data[i] as AttachedTooltip;
            if (holder !== null)
                return holder.message;
        }
        return "no holder";
    }

    // The tooltip of the chip, null while it was never needed
    function tooltipOf(chip: RawChip): Tooltip {
        for (let i = 0; i < chip.data.length; ++i) {
            const holder = chip.data[i] as AttachedTooltip;
            if (holder !== null)
                return holder.tooltip;
        }
        return null;
    }

    // The box of a part in the coordinates of the item, as in tst_filterchip.qml
    function box(item: Item, part: Item): rect {
        return part.mapToItem(item, Qt.rect(0, 0, part.width, part.height));
    }

    function compareBox(actual: rect, expected: var, what: string) {
        fuzzyCompare(actual.x, expected[0], 0.001, what + " x");
        fuzzyCompare(actual.y, expected[1], 0.001, what + " y");
        fuzzyCompare(actual.width, expected[2], 0.001, what + " width");
        fuzzyCompare(actual.height, expected[3], 0.001, what + " height");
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

    // The property is one of the types that have it
    function lower(chip: var) {
        chip.elevated = false;
    }

    function waitForRest(chip: RawChip) {
        tryVerify(() => !testCase.content(chip).moving, 2000);
    }

    // Presses and releases the chip with a finger; what is asked between the two is a function
    function tapWith(chip: RawChip, x: real, pressed: var) {
        const touch = touchEvent(chip);
        touch.press(0, chip, x, chip.height / 2).commit();
        testCase.skipIfActivationLost();
        pressed();
        touch.release(0, chip, x, chip.height / 2).commit();
        testCase.skipIfActivationLost();
    }

    function test_defaults_data(): var {
        return [
            {
                // tapEnabled false (chip.dart:767), Icons.cancel (chip.dart:52)
                tag: "Chip",
                checkable: false,
                interactive: false,
                deleteIcon: "cancel",
                focusPolicy: Qt.NoFocus
            },
            {
                tag: "ActionChip",
                checkable: false,
                interactive: true,
                deleteIcon: "clear",
                focusPolicy: Qt.TabFocus
            },
            {
                tag: "ChoiceChip",
                checkable: true,
                interactive: true,
                deleteIcon: "clear",
                focusPolicy: Qt.TabFocus
            },
            {
                // Icons.clear (input_chip.dart:236)
                tag: "InputChip",
                checkable: false,
                interactive: true,
                deleteIcon: "clear",
                focusPolicy: Qt.TabFocus
            }
        ];
    }

    function test_defaults(data: var) {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, data.tag, {});
        compare(chip.text, "Albums");
        compare(chip.checkable, data.checkable);
        compare(chip.checked, false);
        compare(chip.defaults.interactive, data.interactive);
        // whether it takes a tap is the app's with an InputChip alone (action_chip.dart:225,
        // choice_chip.dart:221)
        compare("interactive" in chip, data.tag === "InputChip");
        compare(chip.deletable, false);
        compare(chip.deleteIcon, data.deleteIcon);
        compare(chip.focusPolicy, data.focusPolicy);
        compare(chip.showCheckmark, true);
        compare(chip.avatar, null);
        compare(chip.tooltip, "");
        compare(chip.leftPadding, 8);
        compare(chip.topPadding, 8);
        compare(labelOf(chip).font.pixelSize, 14);
        compare(labelOf(chip).font.weight, Font.Medium);
        // the sizes are those of a filter chip: 38 high in a tap target of 48, the label 17
        // from the left (tst_filterchip.qml, test_sizes)
        compare(chip.height, 48);
        compare(container(chip).height, 38);
        compare(container(chip).radius, 8);
        fuzzyCompare(chip.width, labelOf(chip).implicitWidth + 34, 0.001);
        compare(container(chip).ink, null);
        compare(container(chip).shadow, null);
    }

    // The flat and the elevated form of each type that has one
    function test_colors_data(): var {
        const rows = [];
        for (const dark of [false, true]) {
            for (const type of ["Chip", "ActionChip", "ChoiceChip", "FilterChip", "InputChip"]) {
                for (const elevated of [false, true]) {
                    if (elevated && (type === "Chip" || type === "InputChip"))
                        continue;
                    rows.push({
                        tag: type + (elevated ? ", elevated" : "") + (dark ? ", dark" : ""),
                        type: type,
                        elevated: elevated,
                        dark: dark
                    });
                }
            }
        }
        return rows;
    }

    function test_colors(data: var) {
        const stage = createStage(Theme.IOS, data.dark);
        const colors = stage.Theme.colorScheme;
        const avatar = createAvatar();
        const chip = createChip(stage, data.type, data.elevated ? {
            avatar: avatar,
            elevated: true
        } : {
            avatar: avatar
        });
        const fill = container(chip);
        const input = data.type === "InputChip";
        const faint = withOpacity(colors.onSurface, 0.12);
        const none = Qt.rgba(0, 0, 0, 0);

        compareColor(fill.color, colors.surface, "surface");
        compareColor(fill.fillColor, data.elevated ? colors.surfaceContainerLow : none, "fill");
        compareColor(fill.sideColor, data.elevated ? none : colors.outlineVariant, "side");
        compareColor(labelOf(chip).color, data.type === "ActionChip" ? colors.onSurface : colors.onSurfaceVariant, "label");
        compareColor(avatar.color, input ? colors.onSurfaceVariant : colors.primary, "avatar");
        compare(avatar.size, 18);
        compare(fill.elevation, data.elevated ? 1 : 0, "elevation");
        compareColor(fill.shadowColor, data.elevated ? colors.shadow : none, "shadow");

        chip.enabled = false;
        waitForRest(chip);
        compareColor(fill.fillColor, data.elevated ? faint : none, "fill, disabled");
        compareColor(fill.sideColor, data.elevated ? none : faint, "side, disabled");
        compareColor(labelOf(chip).color, colors.onSurface, "label, disabled");
        compareColor(avatar.color, colors.onSurface, "avatar, disabled");
        fuzzyCompare(content(chip).contentOpacity, 0x61 / 0xff, 0.0001, "content, disabled");
        compare(fill.elevation, 0, "elevation, disabled");

        if (data.type === "Chip" || data.type === "ActionChip")
            return;
        chip.checked = true;
        waitForRest(chip);
        compareColor(fill.fillColor, faint, "fill, disabled and selected");
        compareColor(fill.sideColor, none, "side, disabled and selected");
        compareColor(labelOf(chip).color, colors.onSurface, "label, disabled and selected");
        compareColor(content(chip).checkmarkColor, colors.onSurface, "check mark, disabled and selected");

        chip.enabled = true;
        waitForRest(chip);
        compareColor(fill.fillColor, colors.secondaryContainer, "fill, selected");
        compareColor(fill.sideColor, none, "side, selected");
        compareColor(labelOf(chip).color, colors.onSecondaryContainer, "label, selected");
        compareColor(content(chip).checkmarkColor, input ? colors.primary : colors.onSecondaryContainer, "check mark, selected");
        compareColor(avatar.color, input ? colors.primary : colors.onSecondaryContainer, "avatar, selected");
        compare(fill.elevation, data.elevated ? 1 : 0, "elevation, selected");
        compareColor(fill.shadowColor, colors.shadow, "shadow, selected");
    }

    function test_deleteIconColors_data(): var {
        return [
            {
                tag: "Chip"
            },
            {
                tag: "InputChip"
            }
        ];
    }

    // deleteIconColor (generated/chip_defaults_m3.g.dart:41,
    // generated/input_chip_defaults_m3.g.dart:62-66)
    function test_deleteIconColors(data: var) {
        const stage = createStage(Theme.IOS, false);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, data.tag, {
            deletable: true
        });
        const icon = deleteIconOf(chip);
        compare(icon.name, data.tag === "Chip" ? "cancel" : "clear");
        compare(icon.size, 18);
        compareColor(icon.color, colors.onSurfaceVariant, "enabled");
        chip.enabled = false;
        compareColor(icon.color, colors.onSurface, "disabled");
        if (data.tag === "Chip")
            return;
        chip.checked = true;
        compareColor(icon.color, colors.onSurface, "disabled and selected");
        chip.enabled = true;
        compareColor(icon.color, colors.onSecondaryContainer, "selected");
    }

    function test_elevatedShadow_data(): var {
        return [
            {
                tag: "ActionChip"
            },
            {
                tag: "ChoiceChip"
            },
            {
                tag: "FilterChip"
            }
        ];
    }

    // An elevated chip has the shadow of the elevation 1 at rest, the same under a press, and
    // none while it is disabled, over 75 ms (chip.dart:980, 1386-1389)
    function test_elevatedShadow(data: var) {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, data.tag, {
            elevated: true
        });
        const fill = container(chip);
        verify(fill.shadow, "made with the chip");
        compare(fill.shadow.elevation, 1);
        compare(fill.shadow.radius, 8);
        compareColor(fill.shadow.color, stage.Theme.colorScheme.shadow, "shadow");
        tapWith(chip, 20, () => {
            verify(chip.down);
            compare(fill.elevation, 1);
        });
        chip.enabled = false;
        verify(fill.animatedElevation > 0, "on its way");
        tryCompare(fill.shadow, "elevation", 0);
        // elevated is a property here, so it may change
        chip.enabled = true;
        chip.checked = false;
        testCase.lower(chip);
        compare(fill.elevation, 0);
        compare(fill.fillColor.a, 0);
        compareColor(fill.sideColor, stage.Theme.colorScheme.outlineVariant, "side");
    }

    // A flat ActionChip has a transparent shadow color, also under the elevation of its press
    // (generated/action_chip_defaults_m3.g.dart:31, 47)
    function test_flatActionChipHasNoShadow() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, "ActionChip", {});
        const fill = container(chip);
        tapWith(chip, 20, () => {
            compare(fill.elevation, 1);
            tryCompare(fill, "animatedElevation", 1);
        });
        compare(fill.shadow, null);
    }

    // An InputChip has no pressElevation (chip.dart:1332-1333), a ChoiceChip has 1
    // (choice_chip.dart:302), and a selected chip has the scheme's shadow color
    function test_pressElevationOfASelectedChip() {
        const stage = createStage(Theme.IOS, false);
        const input = createChip(stage, "InputChip", {
            checked: true
        });
        tapWith(input, 20, () => {
            verify(input.down);
            compare(container(input).elevation, 0);
        });
        compare(container(input).shadow, null);
        const choice = createChip(stage, "ChoiceChip", {
            checked: true,
            y: 60
        });
        tapWith(choice, 20, () => {
            verify(choice.down);
            compare(container(choice).elevation, 1);
        });
        verify(container(choice).shadow);
    }

    // A tap of an ActionChip clicks and selects nothing; so do Space, Return and Enter
    function test_actionChipClicks() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, "ActionChip", {});
        mouseClick(chip);
        compare(clicks.count, 1);
        verify(!chip.activeFocus, "a click gives no focus");
        chip.forceActiveFocus(Qt.TabFocusReason);
        verify(chip.visualFocus);
        compare(container(chip).ink.stateLayer.focused, true);
        keyClick(Qt.Key_Space);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        compare(clicks.count, 4);
        compare(toggles.count, 0);
        compare(chip.checked, false);
        compare(chip.checkmarkItem, null);
        chip.enabled = false;
        mouseClick(chip);
        compare(clicks.count, 4);
    }

    // The source calls onSelected with the other value, also of the chip that is selected
    // (chip.dart:1109); in an exclusive ButtonGroup one of the set is selected
    function test_choiceChip() {
        const stage = createStage(Theme.MacOS, false);
        const alone = createChip(stage, "ChoiceChip", {});
        mouseClick(alone);
        compare(alone.checked, true);
        compare(toggles.count, 1);
        verify(alone.checkmarkItem);
        mouseClick(alone);
        compare(alone.checked, false);

        const group = createTemporaryObject(groupComponent, testCase) as ButtonGroup;
        const first = createChip(stage, "ChoiceChip", {
            checked: true,
            y: 60
        });
        const second = createChip(stage, "ChoiceChip", {
            y: 120
        });
        group.addButton(first);
        group.addButton(second);
        mouseClick(second);
        compare(first.checked, false);
        compare(second.checked, true);
        mouseClick(second);
        compare(second.checked, true, "one of the set stays selected");
    }

    // onPressed, onSelected and onDeleted of an InputChip (input_chip.dart:103-106)
    function test_inputChip() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, "InputChip", {});
        mouseClick(chip);
        compare(clicks.count, 1);
        compare(toggles.count, 0);
        compare(chip.checked, false);
        chip.checkable = true;
        mouseClick(chip);
        compare(chip.checked, true);
        compare(toggles.count, 1);
        waitForRest(chip);
        verify(chip.checkmarkItem);
        chip.deletable = true;
        waitForRest(chip);
        mouseClick(chip.deleteButtonItem);
        compare(deletes.count, 1);
        compare(toggles.count, 1);
        compare(chip.checked, true);
    }

    // Without onPressed and onSelected an InputChip keeps its colors while it can be deleted,
    // and looks disabled otherwise (input_chip.dart:270)
    function test_inputChipWithoutATap() {
        const stage = createStage(Theme.MacOS, false);
        const colors = stage.Theme.colorScheme;
        const chip = createChip(stage, "InputChip", {
            interactive: false,
            deletable: true
        }) as InputChip;
        compareColor(labelOf(chip).color, colors.onSurfaceVariant, "label");
        compare(content(chip).contentOpacity, 1);
        mouseClick(chip, 20, chip.height / 2);
        compare(clicks.count, 0);
        mouseClick(chip.deleteButtonItem);
        compare(deletes.count, 1);
        chip.deletable = false;
        waitForRest(chip);
        compareColor(labelOf(chip).color, colors.onSurface, "label, neither");
        compareColor(container(chip).sideColor, withOpacity(colors.onSurface, 0.12), "side, neither");
        fuzzyCompare(content(chip).contentOpacity, 0x61 / 0xff, 0.0001);
        chip.interactive = true;
        waitForRest(chip);
        compareColor(labelOf(chip).color, colors.onSurfaceVariant, "label, tapped again");
        mouseClick(chip);
        compare(clicks.count, 1);
    }

    // A Chip takes no tap, focus or key and shows no state (chip.dart:767, 997-1001,
    // 1399-1406); a press on it goes to what lies behind it
    function test_chipTakesNothing() {
        const stage = createStage(Theme.MacOS, false);
        const behind = createTemporaryObject(areaComponent, stage) as MouseArea;
        const chip = createChip(stage, "Chip", {
            x: 20,
            y: 20
        });
        taps.target = behind;
        taps.clear();
        const colors = stage.Theme.colorScheme;
        compareColor(labelOf(chip).color, colors.onSurfaceVariant, "it is not disabled");
        compare(content(chip).contentOpacity, 1);
        mouseMove(chip, chip.width / 2, chip.height / 2);
        mouseClick(chip);
        compare(taps.count, 1);
        tapWith(chip, 20, () => verify(!chip.down));
        compare(taps.count, 2);
        compare(clicks.count, 0);
        chip.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        compare(clicks.count, 0);
        verify(!container(chip).hovered);
        compare(container(chip).ink, null);
    }

    // The delete button of a Chip works on its own: the chip around it shows nothing, also not
    // the focus (ink_well.dart:1180-1191), and the press is a tap down at once, since no tap
    // of the chip competes (flutter: gestures/arena.dart:254-276)
    function test_chipDeletes() {
        const stage = createStage(Theme.MacOS, false);
        const behind = createTemporaryObject(areaComponent, stage) as MouseArea;
        const chip = createChip(stage, "Chip", {
            deletable: true,
            x: 20,
            y: 20
        });
        taps.target = behind;
        taps.clear();
        const button = deleteButtonOf(chip);
        compare(button.tooltip, "Delete");
        mousePress(button);
        testCase.skipIfActivationLost();
        compare(button.inkDown, true, "at once");
        verify(!chip.down);
        mouseRelease(button);
        compare(deletes.count, 1);
        compare(taps.count, 0);
        compare(clicks.count, 0);

        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        compare(container(chip).deleteInk.stateLayer.focused, true);
        compare(container(chip).ink, null, "the chip shows no focus");
        keyClick(Qt.Key_Space);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        compare(deletes.count, 4);

        chip.enabled = false;
        mouseClick(button);
        compare(deletes.count, 4);
    }

    // A finger on it competes with the long press of the tooltip (flutter:
    // widgets/raw_tooltip.dart:632-650) until the tap's deadline; without a tooltip it does not
    function test_chipDeleteByTouch() {
        const stage = createStage(Theme.IOS, false);
        const chip = createChip(stage, "Chip", {
            deletable: true
        });
        const button = deleteButtonOf(chip);
        const x = button.x + chip.deleteButtonItem.parent.x + button.width / 2;
        tapWith(chip, x, () => {
            verify(button.down);
            compare(button.inkDown, false);
            tryCompare(button, "inkDown", true);
        });
        compare(deletes.count, 1);
        chip.deleteButtonTooltipMessage = "";
        tapWith(chip, x, () => compare(button.inkDown, true));
        compare(deletes.count, 2);
    }

    // While it can be tapped again it is a stop for the keyboard again, and one that has the
    // focus gives it up when it no longer can
    function test_interactiveChanges() {
        const stage = createStage(Theme.MacOS, false);
        const chip = createChip(stage, "InputChip", {}) as InputChip;
        chip.forceActiveFocus(Qt.TabFocusReason);
        verify(chip.activeFocus);
        chip.interactive = false;
        verify(!chip.activeFocus);
        compare(chip.focusPolicy, Qt.NoFocus);
        chip.interactive = true;
        compare(chip.focusPolicy, Qt.TabFocus);
        chip.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        compare(clicks.count, 1);
    }

    // The tooltip is there with onPressed or onSelected (chip.dart:1421-1423), which a disabled
    // InputChip still has (input_chip.dart:270) and the other disabled ones do not; a Chip has
    // none at all
    function test_tooltip() {
        const stage = createStage(Theme.MacOS, false);
        for (const type of ["ActionChip", "ChoiceChip", "InputChip", "Chip"]) {
            const chip = createChip(stage, type, {
                tooltip: "Albums only"
            });
            compare(shownTooltip(chip), type === "Chip" ? "" : "Albums only", type);
            chip.enabled = false;
            compare(shownTooltip(chip), type === "InputChip" ? "Albums only" : "", type + ", disabled");
        }
        const input = createChip(stage, "InputChip", {
            tooltip: "Albums only",
            interactive: false,
            deletable: true
        });
        compare(shownTooltip(input), "", "no tap, no tooltip");
    }

    // A mouse that rests on a disabled InputChip opens the tooltip, and so does a finger that
    // stays on it; on a disabled ActionChip neither does
    function test_tooltipOfADisabledChip_data(): var {
        return [
            {
                tag: "InputChip, mouse",
                type: "InputChip",
                finger: false
            },
            {
                tag: "InputChip, finger",
                type: "InputChip",
                finger: true
            },
            {
                tag: "ActionChip, mouse",
                type: "ActionChip",
                finger: false
            },
            {
                tag: "ActionChip, finger",
                type: "ActionChip",
                finger: true
            }
        ];
    }

    function test_tooltipOfADisabledChip(data: var) {
        const stage = createStage(data.finger ? Theme.IOS : Theme.MacOS, false);
        const chip = createChip(stage, data.type, {
            x: 100,
            y: 100,
            tooltip: "Albums only",
            enabled: false
        });
        const x = chip.x + chip.width / 2;
        const y = chip.y + chip.height / 2;
        const touch = touchEvent(stage);
        if (data.finger) {
            touch.press(0, stage, x, y).commit();
            testCase.skipIfActivationLost();
        } else {
            mouseMove(stage, 400, 20);
            mouseMove(stage, x, y);
        }
        if (data.type === "InputChip") {
            tryVerify(() => testCase.tooltipOf(chip)?.opened ?? false, 2000);
            compare((tooltipOf(chip).labelItem as Text).text, "Albums only");
        } else {
            wait(700); // the long press is 500 ms
            verify(!(tooltipOf(chip)?.visible ?? false));
        }
        if (data.finger)
            touch.release(0, stage, x, y).commit();
        else
            mouseMove(stage, 400, 20);
        compare(clicks.count, 0);
        tryVerify(() => !(testCase.tooltipOf(chip)?.visible ?? false), 3000);
    }

    // Right to left the avatar is at the right end and the delete button at the left
    function test_mirrored() {
        const stage = createStage(Theme.IOS, false);
        const avatar = createAvatar();
        const chip = createChip(stage, "InputChip", {
            avatar: avatar,
            deletable: true
        });
        chip.LayoutMirroring.enabled = true;
        const middle = item => item.mapToItem(chip, item.width / 2, 0).x;
        verify(middle(avatar) > middle(chip.labelItem));
        verify(middle(chip.deleteIconItem) < middle(chip.labelItem));
        mouseClick(chip, middle(chip.deleteIconItem), chip.height / 2);
        compare(deletes.count, 1);
        compare(clicks.count, 0);
    }

    // Every type lays out a chip without a text as FilterChip does (tst_filterchip.qml,
    // RawChip.qml): a square as high as the container, in the middle of the padded tap target,
    // with the avatar in its middle, left to right and right to left
    function test_withoutText_data(): var {
        const rows = [];
        for (const type of ["Chip", "ActionChip", "ChoiceChip", "InputChip"]) {
            for (const mirrored of [false, true]) {
                rows.push({
                    tag: type + (mirrored ? ", rtl" : ", ltr"),
                    type: type,
                    mirrored: mirrored
                });
            }
        }
        return rows;
    }

    function test_withoutText(data: var) {
        const stage = createStage(Theme.IOS, false);
        const avatar = createAvatar();
        const chip = createChip(stage, data.type, {
            text: "",
            avatar: avatar
        });
        chip.LayoutMirroring.enabled = data.mirrored;
        compare(chip.width, 48);
        compare(chip.height, 48);
        compareBox(box(chip, chip.background), [5, 5, 38, 38], "container");
        compareBox(box(chip.background, avatar), [10, 10, 18, 18], "avatar");
        compare(labelOf(chip).width, 0);
    }

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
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
        id: taps

        signalName: "clicked"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: areaComponent

        MouseArea {
            anchors.fill: parent
        }
    }

    Component {
        id: groupComponent

        ButtonGroup {}
    }

    Component {
        id: plainComponent

        Chip {
            text: "Albums"
        }
    }

    Component {
        id: actionComponent

        ActionChip {
            text: "Albums"
        }
    }

    Component {
        id: choiceComponent

        ChoiceChip {
            text: "Albums"
        }
    }

    Component {
        id: filterComponent

        FilterChip {
            text: "Albums"
        }
    }

    Component {
        id: inputComponent

        InputChip {
            text: "Albums"
        }
    }

    Component {
        id: avatarComponent

        Icon {
            name: "album"
        }
    }

    name: "Chips"
    when: windowShown
}
