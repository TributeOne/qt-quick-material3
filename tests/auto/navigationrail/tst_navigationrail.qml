// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// NavigationRail and NavigationRailDestination (navigation_rail.dart,
// generated/navigation_rail_defaults_m3.g.dart), at rest: the sizes and places of the rail's
// three label types and of its extended form, leading and trailing, the alignment of the group,
// a rail that scrolls, the colors of the states, the choice by a tap and by the keyboard, the
// window's insets and a mirrored rail. The motion: tst_navigationrailanimation.cpp and
// tst_navigationrailspring.cpp; assistive technology: tst_navigationrailaccessible.cpp.
TestCase {
    id: testCase

    function createStage(properties: var): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.Window.contentItem) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.IOS;
        stage.Theme.brightness = Theme.Light;
        const rail = stage.rail;
        for (const name in properties)
            rail[name] = properties[name];
        testCase.polished(rail);
        return stage;
    }

    // The rectangle of an item in the coordinates of another
    function rectOf(item: Item, inItem: Item): rect {
        const at = item.mapToItem(inItem, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    // Insets of the safe area, on the window's content item
    function setInsets(item: Item, left: real, top: real, right: real, bottom: real) {
        item.SafeArea.additionalMargins.left = left;
        item.SafeArea.additionalMargins.top = top;
        item.SafeArea.additionalMargins.right = right;
        item.SafeArea.additionalMargins.bottom = bottom;
    }

    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, color.a * opacity);
    }

    // The same color, in the 8 bits per channel a Text keeps of it
    function sameColor(actual: color, expected: color): bool {
        const step = 1 / 255;
        return Math.abs(actual.r - expected.r) <= step && Math.abs(actual.g - expected.g) <= step && Math.abs(actual.b - expected.b) <= step && Math.abs(actual.a - expected.a) <= step;
    }

    // The column of the destinations is laid out
    function polished(rail: NavigationRail) {
        waitForItemPolished(rail.tabListItem);
        waitForItemPolished(rail.tabListItem);
    }

    // also when a test has failed half way
    function cleanup() {
        setInsets(testCase.Window.contentItem, 0, 0, 0, 0);
    }

    function test_defaults() {
        const rail = createStage({}).rail;
        compare(rail.labelType, NavigationRail.None); // navigation_rail_defaults_m3.g.dart:13-18
        compare(rail.minWidth, 80);
        compare(rail.minExtendedWidth, 256);
        compare(rail.groupAlignment, -1);
        compare(rail.elevation, 0);
        compare(rail.useIndicator, true);
        compare(rail.extended, false); // navigation_rail.dart:103, 121-123
        compare(rail.extendedProgress, 0);
        compare(rail.leadingAtTop, true);
        compare(rail.trailingAtBottom, false);
        compare(rail.scrollable, false);
        compare(rail.mainAxisAlignment, NavigationRail.Unset);
        compare(rail.currentIndex, 0);
        compare(rail.count, 3);
    }

    // 6 + 32 + 6 (navigation_rail.dart:769-794, 1211) in minWidth, the first one 8 below the top
    // (:588)
    function test_none() {
        const stage = createStage({});
        const rail = stage.rail;
        compare(rail.implicitWidth, 80);
        compare(rail.implicitHeight, 8 + 3 * 44);
        for (let i = 0; i < 3; ++i)
            compare(rectOf(rail.itemAt(i), rail), Qt.rect(0, 8 + 44 * i, 80, 44), "destination " + i);
        compare(rectOf(rail.background, rail), Qt.rect(0, 0, rail.width, rail.height));
        compare(rectOf(stage.first.indicatorItem, stage.first), Qt.rect(12, 6, 56, 32));
        compare(rectOf(stage.first.iconItem, stage.first), Qt.rect(28, 10, 24, 24));
        compare(rectOf(stage.second.iconItem, stage.second), Qt.rect(28, 10, 24, 24));
        compare(stage.second.indicatorItem, null);
        compare(stage.first.labelItem, null);
    }

    // The icon box, 4, the label's 16 and 12 (navigation_rail.dart:920-965, 1206-1211)
    function test_all() {
        const stage = createStage({
            labelType: NavigationRail.All
        });
        const rail = stage.rail;
        compare(rail.implicitWidth, 80);
        compare(rail.implicitHeight, 8 + 3 * 64);
        compare(rectOf(stage.second, rail), Qt.rect(0, 72, 80, 64));
        compare(rectOf(stage.first.indicatorItem, stage.first), Qt.rect(12, 0, 56, 32));
        compare(rectOf(stage.first.iconItem, stage.first), Qt.rect(28, 4, 24, 24));
        for (const destination of [stage.first, stage.second]) {
            const label = destination.labelItem as Text;
            compare(rectOf(label, destination), Qt.rect((80 - label.width) / 2, 36, label.width, 16));
            compare(label.opacity, 1);
        }
    }

    // The label of the chosen one; that of another keeps its width and has no height
    // (navigation_rail.dart:849-919)
    function test_selected() {
        const stage = createStage({
            labelType: NavigationRail.Selected
        });
        compare(stage.first.height, 64);
        compare(stage.first.labelItem.opacity, 1);
        compare(rectOf(stage.first.labelItem, stage.first).y, 36);
        compare(stage.second.height, 32 + 12);
        compare(stage.second.labelItem.opacity, 0);
        compare(rectOf(stage.second.iconItem, stage.second), Qt.rect(28, 4, 24, 24));
        compare(stage.rail.implicitHeight, 8 + 64 + 2 * 44);
    }

    // A label wider than the 80 less its 8 at each side makes its destination and the rail
    // wider, the others stay in the middle (navigation_rail.dart:943-948, the Columns)
    function test_wideLabel_data(): var {
        return [
            {
                tag: "all",
                labelType: NavigationRail.All
            },
            {
                // also while it is not shown: widthFactor 1 (:907)
                tag: "selected",
                labelType: NavigationRail.Selected
            }
        ];
    }

    function test_wideLabel(data: var) {
        const stage = createStage({
            labelType: data.labelType
        });
        stage.third.text = "Recently played albums";
        testCase.polished(stage.rail);
        const label = stage.third.labelItem as Text;
        verify(label.implicitWidth > 80, label.implicitWidth);
        compare(stage.rail.implicitWidth, label.implicitWidth + 16);
        compare(stage.third.width, label.implicitWidth + 16);
        compare(stage.first.width, 80);
        compare(rectOf(stage.first, stage.rail).x, (stage.rail.width - 80) / 2);
        // a rail that is given less: the label wraps
        stage.rail.width = 96;
        testCase.polished(stage.rail);
        compare(stage.third.width, 96);
        verify(label.lineCount > 1);
        compare(label.width, 80);
    }

    // The icon box as without a label, the label from minWidth on in the middle of the height
    // (navigation_rail.dart:807-848), the rail 256 wide
    function test_extended() {
        const stage = createStage({
            extended: true
        });
        const rail = stage.rail;
        tryCompare(rail, "extendedProgress", 1);
        testCase.polished(rail);
        compare(rail.implicitWidth, 256);
        compare(rail.implicitHeight, 8 + 3 * 44);
        compare(rectOf(stage.first, rail), Qt.rect(0, 8, 256, 44));
        compare(rectOf(stage.first.indicatorItem, stage.first), Qt.rect(12, 6, 56, 32));
        const label = stage.second.labelItem as Text;
        compare(rectOf(label, stage.second), Qt.rect(80, 14, label.implicitWidth, 16));
        compare(label.opacity, 1);
        rail.minExtendedWidth = 200;
        testCase.polished(rail);
        compare(rail.implicitWidth, 200);
        // wider than that: minWidth, the label and 8 (:839-842)
        stage.second.text = "Everything that was played in the last few weeks";
        testCase.polished(rail);
        verify(label.implicitWidth > 120);
        compare(rail.implicitWidth, 80 + label.implicitWidth + 8);
    }

    // extended is for NavigationRail.None (the assertion, navigation_rail.dart:130)
    function test_extendedWithLabelsBelow() {
        const stage = createStage({
            labelType: NavigationRail.All,
            extended: true
        });
        tryCompare(stage.rail, "extendedProgress", 1);
        testCase.polished(stage.rail);
        compare(stage.rail.implicitWidth, 80);
        compare(stage.first.height, 64);
    }

    // minWidth 56, the source's compact rail (navigation_rail.dart:298-299)
    function test_minWidth() {
        const stage = createStage({
            minWidth: 56
        });
        compare(stage.rail.implicitWidth, 56);
        compare(rectOf(stage.first.indicatorItem, stage.first), Qt.rect(0, 6, 56, 32));
    }

    // Without an indicator the icon is alone in its place, 24 high (navigation_rail.dart:1081-1084)
    function test_noIndicator_data(): var {
        return [
            {
                tag: "none",
                labelType: NavigationRail.None,
                height: 36,
                iconY: 6
            },
            {
                tag: "all",
                labelType: NavigationRail.All,
                height: 24 + 4 + 16 + 12,
                iconY: 0
            }
        ];
    }

    function test_noIndicator(data: var) {
        const stage = createStage({
            labelType: data.labelType,
            useIndicator: false
        });
        compare(stage.first.indicatorItem, null);
        compare(stage.first.height, data.height);
        compare(rectOf(stage.first.iconItem, stage.first), Qt.rect(28, data.iconY, 24, 24));
        // the ink keeps its box from there on, not rounded (:1040-1052, 551)
        const ink = findChild(stage.first, "pressLayer") as StateLayer;
        compare(rectOf(ink, stage.first), Qt.rect(12, data.iconY, 56, 32));
        compare(ink.radius, 0);
        verify(Qt.colorEqual((stage.first.iconItem as Icon).color, stage.Theme.colorScheme.onSecondaryContainer));
    }

    // labelMedium (navigation_rail_defaults_m3.g.dart:30, 35), at the text scale as it is
    function test_labelStyle() {
        const stage = createStage({
            labelType: NavigationRail.All
        });
        const labelMedium = stage.Theme.textTheme.labelMedium;
        const label = stage.first.labelItem as Text;
        compare(label.font.pixelSize, labelMedium.font.pixelSize);
        compare(label.font.weight, labelMedium.font.weight);
        compare(label.font.letterSpacing, labelMedium.font.letterSpacing);
        compare(label.lineHeight, 16);
        stage.Theme.platform = Theme.Android;
        stage.Theme.textScale = 2;
        compare(label.font.pixelSize, 24);
        compare(label.lineHeight, 32);
        testCase.polished(stage.rail);
        compare(stage.first.height, 32 + 4 + 32 + 12);
    }

    // The rail surface (navigation_rail_defaults_m3.g.dart:26), the indicator secondaryContainer
    // (:49), the icons onSecondaryContainer and onSurfaceVariant (:40, 45), the labels onSurface
    // (:30, 35); disabled both onSurface at 0.38 (navigation_rail.dart:742-753)
    function test_colors_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light
            },
            {
                tag: "dark",
                brightness: Theme.Dark
            }
        ];
    }

    function test_colors(data: var) {
        const stage = createStage({
            labelType: NavigationRail.All
        });
        stage.Theme.brightness = data.brightness;
        const colors = stage.Theme.colorScheme;
        verify(Qt.colorEqual((stage.rail.background as Rectangle).color, colors.surface));
        verify(Qt.colorEqual((stage.first.indicatorItem as Rectangle).color, colors.secondaryContainer));
        verify(Qt.colorEqual((stage.first.iconItem as Icon).color, colors.onSecondaryContainer));
        verify(Qt.colorEqual((stage.first.labelItem as Text).color, colors.onSurface));
        verify(Qt.colorEqual((stage.second.iconItem as Icon).color, colors.onSurfaceVariant));
        verify(Qt.colorEqual((stage.second.labelItem as Text).color, colors.onSurface));
        const disabled = testCase.withOpacity(colors.onSurface, 0.38);
        stage.second.enabled = false;
        verify(Qt.colorEqual((stage.second.iconItem as Icon).color, disabled));
        verify(testCase.sameColor((stage.second.labelItem as Text).color, disabled));
        // a disabled destination that is chosen keeps its indicator
        stage.first.enabled = false;
        verify(stage.first.indicatorItem);
        verify(Qt.colorEqual((stage.first.iconItem as Icon).color, disabled));
        // the app's colors
        stage.rail.backgroundColor = "#00ff00";
        stage.rail.indicatorColor = "#ff0000";
        verify(Qt.colorEqual((stage.rail.background as Rectangle).color, "#00ff00"));
        verify(Qt.colorEqual((stage.first.indicatorItem as Rectangle).color, "#ff0000"));
    }

    // The highlight in the theme's highlightColor, the ripple primary at 0.12
    // (navigation_rail.dart:969-975; theme_data.dart:597), or primary itself where it is
    // translucent
    function test_inkColors() {
        const stage = createStage({});
        const ink = findChild(stage.first, "pressLayer") as StateLayer;
        const primary = stage.Theme.colorScheme.primary;
        verify(Qt.colorEqual(ink.color, "#66bcbcbc"));
        verify(Qt.colorEqual(ink.rippleColor, testCase.withOpacity(primary, 0.12)));
        compare(ink.pressedOpacity, 1);
        stage.Theme.brightness = Theme.Dark;
        verify(Qt.colorEqual(ink.color, "#40cccccc"));
    }

    // The hover in primary at 0.04 over the icon's box (navigation_rail.dart:973-975) and nothing of
    // the theme's hoverColor
    function test_hover() {
        const stage = createStage({});
        const layer = findChild(stage.second, "hoverLayer") as StateLayer;
        const primary = stage.Theme.colorScheme.primary;
        verify(Qt.colorEqual(layer.color, testCase.withOpacity(primary, 0.04)));
        compare(layer.hoverOpacity, 1);
        compare((iconBoxOf(stage.second) as NavigationIcon).hoverOpacity, 0);
        verify(!layer.hovered);
        mouseMove(stage.second, 4, 4);
        mouseMove(stage.second, 5, 5);
        tryCompare(layer, "hovered", true);
        compare(rectOf(layer, stage.second), Qt.rect(12, 6, 56, 32));
        mouseMove(stage.first, 5, 5);
        tryCompare(layer, "hovered", false);
    }

    function iconBoxOf(destination: NavigationRailDestination): Item {
        return findChild(destination, "hoverLayer").parent;
    }

    // Beside a label higher than the icon box that box is in its middle, and the ink stays 6 below
    // the padding (navigation_rail.dart:772-775, 1047)
    function test_inkBesideAHighLabel() {
        const stage = createStage({
            extended: true
        });
        stage.second.text = "a\nb\nc\nd\ne";
        testCase.polished(stage.rail);
        tryCompare(stage.rail, "extendedProgress", 1);
        compare(stage.second.height, 80);
        compare(rectOf(stage.second.iconItem, stage.second).y, 28);
        for (const name of ["pressLayer", "hoverLayer"])
            compare(rectOf(findChild(stage.second, name), stage.second), Qt.rect(12, 6, 56, 32), name);
        stage.second.padding = 10;
        testCase.polished(stage.rail);
        compare(rectOf(findChild(stage.second, "pressLayer"), stage.second).y, 16);
    }

    // A Badge on the icon of a destination, as docs/components.md has it
    function test_badge() {
        const stage = createStage({});
        const badge = createTemporaryObject(badgeComponent, stage.first.iconItem) as Badge;
        compare(rectOf(badge, stage.first), rectOf(stage.first.iconItem, stage.first));
        verify(badge.background.visible);
        compare(stage.rail.count, 3);
        compare(stage.first.width, 80);
        compare(stage.first.height, 44);
        stage.rail.labelType = NavigationRail.All;
        testCase.polished(stage.rail);
        compare(rectOf(badge, stage.first), Qt.rect(28, 4, 24, 24));
    }

    function test_elevation() {
        const stage = createStage({});
        const fill = stage.rail.background;
        compare((fill.children[0] as Loader).item, null);
        stage.rail.elevation = 3;
        const shadow = (fill.children[0] as Loader).item as ElevationShadow;
        verify(shadow);
        compare(shadow.elevation, 3);
        compare(shadow.width, stage.rail.width);
    }

    // What the destinations ask their rail is not theirs to show, and the source's arguments
    // that have no effect are not there (navigation_rail.dart:1175, 1178, 550-551)
    function test_names() {
        const stage = createStage({});
        for (const name of ["column", "focusBeside", "indicatorColor", "tooltip"])
            verify(!(name in stage.first), name);
    }

    function test_selectedIcon() {
        const stage = createStage({});
        compare((stage.second.iconItem as Icon).name, "search");
        stage.rail.currentIndex = 1;
        compare((stage.first.iconItem as Icon).name, "library_music");
        compare((stage.second.iconItem as Icon).name, "manage_search");
    }

    // A tap anywhere on a destination chooses it (navigation_rail.dart:552-556, 981-997)
    function test_tap() {
        const stage = createStage({});
        mouseClick(stage.third, 3, 42);
        compare(stage.rail.currentIndex, 2);
        compare(stage.rail.currentItem, stage.third);
        compare(stage.clicks, 1);
        verify(stage.third.checked);
        verify(!stage.first.checked);
        // the chosen one again
        mouseClick(stage.third);
        compare(stage.clicks, 2);
        compare(stage.rail.currentIndex, 2);
        verify(stage.third.checked);
        const touch = touchEvent(stage.rail);
        touch.press(0, stage.rail, 40, 70).commit();
        touch.release(0, stage.rail, 40, 70).commit();
        compare(stage.rail.currentIndex, 1);
        stage.third.enabled = false;
        mouseClick(stage.third);
        compare(stage.rail.currentIndex, 1);
    }

    // selectedIndex null (navigation_rail.dart:183-185, 125): none is chosen, and a tap chooses
    function test_noneChosen() {
        const stage = createStage({});
        stage.rail.currentIndex = -1;
        compare(stage.rail.currentItem, null);
        for (const destination of [stage.first, stage.second, stage.third])
            verify(!destination.checked);
        mouseClick(stage.second);
        compare(stage.rail.currentIndex, 1);
        verify(stage.second.checked);
        const bare = createTemporaryObject(noneComponent, testCase) as NavigationRail;
        compare(bare.currentIndex, -1);
        verify(!bare.itemAt(0).checked);
    }

    // Every destination is a focus stop; the up and down arrow keys move the focus and choose
    // nothing, Space, Return and Enter choose (flutter 3.47.9: widgets/app.dart:1265-1282)
    function test_keyboard() {
        const stage = createStage({});
        stage.first.forceActiveFocus(Qt.TabFocusReason);
        verify(stage.first.visualFocus);
        keyClick(Qt.Key_Down);
        verify(stage.second.activeFocus);
        compare(stage.rail.currentIndex, 0);
        keyClick(Qt.Key_Space);
        compare(stage.rail.currentIndex, 1);
        keyClick(Qt.Key_Down);
        verify(stage.third.activeFocus);
        keyClick(Qt.Key_Return);
        compare(stage.rail.currentIndex, 2);
        keyClick(Qt.Key_Down);
        verify(stage.third.activeFocus);
        keyClick(Qt.Key_Up);
        keyClick(Qt.Key_Up);
        verify(stage.first.activeFocus);
        keyClick(Qt.Key_Enter);
        compare(stage.rail.currentIndex, 0);
        // a disabled destination is passed over
        stage.second.enabled = false;
        keyClick(Qt.Key_Down);
        verify(stage.third.activeFocus);
        // a click gives no focus
        mouseClick(stage.first);
        verify(!stage.first.activeFocus);
        verify(stage.third.activeFocus);
    }

    // 8, leading, 8, the group; trailing below the destinations or at the lower end
    // (navigation_rail.dart:515-568, 586-598)
    function test_leadingAndTrailing_data(): var {
        return [
            {
                tag: "default",
                leadingAtTop: true,
                trailingAtBottom: false,
                alignment: -1,
                leadingY: 8,
                firstY: 64,
                trailingY: 64 + 132
            },
            {
                // the group is the destinations and trailing, 132 + 30, in the 500 - 64
                tag: "middle",
                leadingAtTop: true,
                trailingAtBottom: false,
                alignment: 0,
                leadingY: 8,
                firstY: 64 + (436 - 162) / 2,
                trailingY: 64 + (436 - 162) / 2 + 132
            },
            {
                tag: "trailing at the bottom",
                leadingAtTop: true,
                trailingAtBottom: true,
                alignment: 1,
                leadingY: 8,
                firstY: 500 - 30 - 132,
                trailingY: 470
            },
            {
                // the group is all of it, 48 + 8 + 132 + 30, in the 500 - 8
                tag: "leading in the group",
                leadingAtTop: false,
                trailingAtBottom: false,
                alignment: 1,
                leadingY: 500 - 218,
                firstY: 500 - 162,
                trailingY: 470
            }
        ];
    }

    function test_leadingAndTrailing(data: var) {
        const stage = createStage({
            leadingAtTop: data.leadingAtTop,
            trailingAtBottom: data.trailingAtBottom,
            groupAlignment: data.alignment
        });
        stage.rail.leading = stage.leading;
        stage.rail.trailing = stage.trailing;
        testCase.polished(stage.rail);
        compare(rectOf(stage.leading, stage.rail), Qt.rect(12, data.leadingY, 56, 48));
        compare(rectOf(stage.first, stage.rail), Qt.rect(0, data.firstY, 80, 44));
        compare(rectOf(stage.trailing, stage.rail), Qt.rect(20, data.trailingY, 40, 30));
        compare(stage.rail.implicitHeight, 8 + 56 + 132 + 30);
        // taken out again
        stage.rail.leading = null;
        stage.rail.trailing = null;
        testCase.polished(stage.rail);
        compare(stage.leading.parent, null);
        compare(stage.trailing.parent, null);
        compare(stage.rail.implicitHeight, 8 + 132);
    }

    // From one place to the other
    function test_leadingChangesItsPlace() {
        const stage = createStage({});
        stage.rail.leading = stage.leading;
        stage.rail.groupAlignment = 1;
        compare(rectOf(stage.leading, stage.rail).y, 8);
        stage.rail.leadingAtTop = false;
        testCase.polished(stage.rail);
        compare(rectOf(stage.leading, stage.rail).y, 500 - 132 - 56);
        stage.rail.leadingAtTop = true;
        testCase.polished(stage.rail);
        compare(rectOf(stage.leading, stage.rail).y, 8);
    }

    // MainAxisAlignment in the group, which fills the room then (navigation_rail.dart:516-517):
    // its children are leading, the 8, the destinations, 132 high, and trailing (:519-566;
    // flutter 3.47.9: rendering/flex.dart:228-265). In the group are 48 + 8 + 132 + 30 = 218 of
    // 492, 274 are left
    function test_mainAxisAlignment_data(): var {
        const rest = 274;
        return [
            {
                tag: "start",
                alignment: NavigationRail.Start,
                first: 0,
                between: 0
            },
            {
                tag: "end",
                alignment: NavigationRail.End,
                first: rest,
                between: 0
            },
            {
                tag: "center",
                alignment: NavigationRail.Center,
                first: rest / 2,
                between: 0
            },
            {
                tag: "space between",
                alignment: NavigationRail.SpaceBetween,
                first: 0,
                between: rest / 3
            },
            {
                tag: "space around",
                alignment: NavigationRail.SpaceAround,
                first: rest / 8,
                between: rest / 4
            },
            {
                tag: "space evenly",
                alignment: NavigationRail.SpaceEvenly,
                first: rest / 5,
                between: rest / 5
            }
        ];
    }

    function test_mainAxisAlignment(data: var) {
        const stage = createStage({
            leadingAtTop: false,
            mainAxisAlignment: data.alignment,
            // has no effect then (:371)
            groupAlignment: 0
        });
        stage.rail.leading = stage.leading;
        stage.rail.trailing = stage.trailing;
        testCase.polished(stage.rail);
        // the names of both enums are the same value (Item.Center)
        compare(NavigationRail.MainAxisAlignment.Center, NavigationRail.Center);
        const leadingY = 8 + data.first;
        const firstY = leadingY + 48 + data.between + 8 + data.between;
        fuzzyCompare(rectOf(stage.leading, stage.rail).y, leadingY, 1e-6);
        fuzzyCompare(rectOf(stage.first, stage.rail).y, firstY, 1e-6);
        fuzzyCompare(rectOf(stage.third, stage.rail).y, firstY + 88, 1e-6);
        fuzzyCompare(rectOf(stage.trailing, stage.rail).y, firstY + 132 + data.between, 1e-6);
    }

    // The layers of the ink that are on: the hover, the focus and the press are in one place
    function focusLayerOf(destination: NavigationRailDestination): StateLayer {
        for (const child of iconBoxOf(destination).children) {
            const layer = child as StateLayer;
            if (layer !== null && layer.focusOpacity > 0 && layer.objectName === "")
                return layer;
        }
        return null;
    }

    // The same place for the focus, and the ripple begins where the press is
    function test_inkOfFocusAndPressBesideAHighLabel() {
        const stage = createStage({
            extended: true
        });
        stage.second.text = "a\nb\nc\nd\ne";
        testCase.polished(stage.rail);
        tryCompare(stage.rail, "extendedProgress", 1);
        stage.second.forceActiveFocus(Qt.TabFocusReason);
        const focus = focusLayerOf(stage.second);
        verify(focus.focused);
        compare(rectOf(focus, stage.second), Qt.rect(12, 6, 56, 32));
        const ink = findChild(stage.second, "pressLayer") as StateLayer;
        mousePress(stage.second, 40, 30);
        verify(ink.pressed);
        compare(ink.pressX, 40 - 12);
        compare(ink.pressY, 30 - 6);
        mouseRelease(stage.second, 40, 30);
    }

    // The source's column gives a destination the height it asks for (navigation_rail.dart:
    // 526-530); where an app gives it more, the ink begins where the icon box does
    // (navigation_rail.dart:772-775). It is 32 high also without the indicator (:1050).
    function test_inkInAHigherDestination_data(): var {
        return [
            {
                tag: "icon",
                property: "height",
                extended: false,
                useIndicator: true,
                y: (72 - 32) / 2
            },
            {
                tag: "icon, implicitHeight",
                property: "implicitHeight",
                extended: false,
                useIndicator: true,
                y: (72 - 32) / 2
            },
            {
                tag: "extended",
                property: "height",
                extended: true,
                useIndicator: true,
                y: (72 - 32) / 2
            },
            {
                tag: "no indicator",
                property: "height",
                extended: false,
                useIndicator: false,
                y: (72 - 24) / 2
            }
        ];
    }

    function test_inkInAHigherDestination(data: var) {
        const stage = createStage({
            extended: data.extended,
            useIndicator: data.useIndicator
        });
        stage.second[data.property] = 72;
        testCase.polished(stage.rail);
        tryCompare(stage.rail, "extendedProgress", data.extended ? 1 : 0);
        compare(stage.second.height, 72);
        const icon = rectOf(stage.second.iconItem, stage.second);
        compare(icon.y + icon.height / 2, 36);
        for (const layer of [findChild(stage.second, "pressLayer"), findChild(stage.second, "hoverLayer"), focusLayerOf(stage.second)])
            compare(rectOf(layer, stage.second), Qt.rect(12, data.y, 56, 32));
    }

    // A group higher than its room (navigation_rail.dart:570-572)
    function test_scrollable() {
        const stage = createStage({
            scrollable: true
        });
        const view = stage.rail.flickable;
        verify(view);
        // the drag of a mouse does nothing (flutter 3.47.9: widgets/scroll_configuration.dart:120)
        compare(view.acceptedButtons, Qt.NoButton);
        verify(!view.interactive);
        verify(!stage.rail.scrollsNow);
        stage.rail.height = 100;
        testCase.polished(stage.rail);
        verify(stage.rail.scrollsNow);
        verify(view.interactive);
        verify(view.clip);
        compare(rectOf(view, stage.rail), Qt.rect(0, 8, 80, 92));
        compare(view.contentHeight, 132);
        // what gets the focus by a key is shown (flutter 3.47.9: widgets/focus_traversal.dart)
        stage.first.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Down);
        compare(view.contentY, 40);
        keyClick(Qt.Key_Up);
        keyClick(Qt.Key_Up);
        compare(view.contentY, 0);
        // a drag scrolls and chooses nothing
        const touch = touchEvent(stage.rail);
        touch.press(0, stage.rail, 40, 80).commit();
        for (let y = 75; y >= 30; y -= 5) {
            touch.move(0, stage.rail, 40, y).commit();
            // Qt Quick gives a move of a finger on with the next frame
            wait(16);
        }
        touch.release(0, stage.rail, 40, 30).commit();
        verify(view.contentY > 0);
        compare(stage.rail.currentIndex, 0);
        // it scrolls, so nothing is left to distribute
        stage.rail.height = 500;
        stage.rail.mainAxisAlignment = NavigationRail.End;
        testCase.polished(stage.rail);
        compare(view.height, 132);
    }

    // The drag of a mouse scrolls nothing and is a press that leaves
    function test_mouseDrag() {
        const stage = createStage({
            scrollable: true
        });
        stage.rail.height = 100;
        testCase.polished(stage.rail);
        mousePress(stage.rail, 40, 80);
        for (let y = 75; y >= 30; y -= 5)
            mouseMove(stage.rail, 40, y, 16);
        mouseRelease(stage.rail, 40, 30);
        compare(stage.rail.flickable.contentY, 0);
        compare(stage.rail.currentIndex, 0);
    }

    // Without scrollable the source has no scroll view (navigation_rail.dart:570-572): the group
    // is at its top again
    function test_noLongerScrollable() {
        const stage = createStage({
            scrollable: true
        });
        stage.rail.height = 100;
        testCase.polished(stage.rail);
        stage.rail.flickable.contentY = 30;
        compare(rectOf(stage.first, stage.rail).y, 8 - 30);
        stage.rail.scrollable = false;
        compare(rectOf(stage.first, stage.rail).y, 8);
        verify(!stage.rail.scrollsNow);
    }

    // The same while a flick is running
    function test_noLongerScrollableWhileItFlicks() {
        const stage = createStage({
            scrollable: true
        });
        stage.rail.height = 60;
        testCase.polished(stage.rail);
        const view = stage.rail.flickable;
        view.flick(0, -900);
        tryVerify(() => view.contentY > 0);
        verify(view.flicking);
        stage.rail.scrollable = false;
        verify(!view.flicking);
        compare(view.contentY, 0);
        wait(100);
        compare(view.contentY, 0);
    }

    function test_wheel() {
        const stage = createStage({
            scrollable: true
        });
        stage.rail.height = 100;
        testCase.polished(stage.rail);
        const view = stage.rail.flickable;
        mouseWheel(stage.rail, 40, 50, 0, -120);
        tryVerify(() => view.contentY > 0);
        stage.rail.scrollable = false;
        mouseWheel(stage.rail, 40, 50, 0, -120);
        wait(100);
        compare(view.contentY, 0);
        compare(stage.rail.currentIndex, 0);
    }

    // An app's ScrollBar scrolls what scrolls only (navigation_rail.dart:570-572)
    function test_scrollBar() {
        const stage = createStage({});
        stage.rail.height = 100;
        testCase.polished(stage.rail);
        const view = stage.rail.flickable;
        const bar = createTemporaryObject(scrollBarComponent, stage) as T.ScrollBar;
        view.T.ScrollBar.vertical = bar;
        compare(bar.size, 1);
        bar.increase();
        bar.increase();
        compare(view.contentY, 0);
        compare(rectOf(stage.first, stage.rail).y, 8);
        stage.rail.scrollable = true;
        testCase.polished(stage.rail);
        verify(bar.size < 1);
        bar.increase();
        verify(view.contentY > 0);
    }

    // padding (navigation_rail.dart:1189): around a destination without a label, and instead of
    // the 8 at each side with one (:797-798, 885-888)
    function test_padding() {
        const stage = createStage({});
        stage.second.padding = 10;
        testCase.polished(stage.rail);
        compare(stage.second.width, 100);
        compare(stage.second.height, 64);
        compare(rectOf(stage.second.iconItem, stage.second), Qt.rect(38, 20, 24, 24));
        compare(rectOf(stage.first, stage.rail).x, 10);
        stage.rail.labelType = NavigationRail.All;
        testCase.polished(stage.rail);
        // minWidth is outside of it here
        compare(stage.second.width, 80);
        compare(stage.second.height, 84);
        compare(rectOf(stage.second.iconItem, stage.second), Qt.rect(28, 14, 24, 24));
        // the ink is in the middle of the destination, not of what is within the padding
        // (applyXOffset false, :1040-1041)
        stage.rail.labelType = NavigationRail.None;
        stage.second.padding = 0;
        stage.second.leftPadding = 20;
        testCase.polished(stage.rail);
        compare(stage.second.width, 100);
        compare(rectOf(stage.second.iconItem, stage.second).x, 48);
        const ink = findChild(stage.second, "pressLayer") as StateLayer;
        compare(rectOf(ink, stage.second), Qt.rect(22, 6, 56, 32));
        // beside a label at the icon box (:811)
        stage.rail.extended = true;
        tryCompare(stage.rail, "extendedProgress", 1);
        compare(rectOf(ink, stage.second), Qt.rect(32, 6, 56, 32));
    }

    // Right to left: the label at the left of the icon box, which is at the right end
    // (navigation_rail.dart:1042-1044, the Row)
    function test_mirrored() {
        const stage = createStage({
            extended: true
        });
        stage.rail.LayoutMirroring.enabled = true;
        stage.rail.LayoutMirroring.childrenInherit = true;
        tryCompare(stage.rail, "extendedProgress", 1);
        testCase.polished(stage.rail);
        compare(rectOf(stage.first.indicatorItem, stage.first), Qt.rect(256 - 80 + 12, 6, 56, 32));
        const label = stage.first.labelItem;
        compare(rectOf(label, stage.first).x, 256 - 80 - label.width);
        const ink = findChild(stage.first, "pressLayer") as StateLayer;
        compare(rectOf(ink, stage.first), Qt.rect(188, 6, 56, 32));
        stage.rail.labelType = NavigationRail.All;
        testCase.polished(stage.rail);
        compare(rectOf(stage.first.indicatorItem, stage.first).x, 12);
    }

    // The SafeArea at the top, the bottom and the rail's side (navigation_rail.dart:583-585)
    function test_insets() {
        const stage = createStage({});
        const rail = stage.rail;
        setInsets(testCase.Window.contentItem, 20, 24, 10, 34);
        testCase.polished(rail);
        compare(rail.implicitWidth, 100);
        compare(rail.implicitHeight, 24 + 8 + 132 + 34);
        compare(rectOf(stage.first, rail), Qt.rect(20, 32, 80, 44));
        compare(rectOf(rail.background, rail), Qt.rect(0, 0, 100, 500));
        rail.LayoutMirroring.enabled = true;
        testCase.polished(rail);
        compare(rail.implicitWidth, 90);
        compare(rectOf(stage.first, rail), Qt.rect(0, 32, 80, 44));
        rail.LayoutMirroring.enabled = false;
        // below an app bar
        rail.topPadding = 0;
        testCase.polished(rail);
        compare(rectOf(stage.first, rail), Qt.rect(20, 8, 80, 44));
        rail.primary = false;
        testCase.polished(rail);
        compare(rail.implicitWidth, 80);
        compare(rail.implicitHeight, 8 + 132);
    }

    // Destinations that join and leave, and those of a Repeater in their order; the index stays
    function test_dynamic() {
        const stage = createTemporaryObject(repeaterComponent, testCase.Window.contentItem) as RepeaterRail;
        testCase.polished(stage);
        compare(stage.count, 4);
        compare(stage.itemAt(0).text, "Before");
        compare(stage.itemAt(1).text, "a");
        compare(stage.itemAt(3).text, "After");
        stage.currentIndex = 2;
        compare(stage.currentItem.text, "b");
        stage.names.insert(1, {
            name: "between"
        });
        testCase.polished(stage);
        compare(stage.count, 5);
        compare(stage.itemAt(2).text, "between");
        compare(rectOf(stage.itemAt(2), stage).y, 8 + 88);
        compare(stage.currentIndex, 2);
        tryVerify(() => stage.itemAt(2).checked && !stage.itemAt(3).checked);
        stage.names.remove(0, 2);
        testCase.polished(stage);
        compare(stage.count, 3);
        verify(stage.itemAt(2).checked);
        compare(stage.itemAt(2).text, "After");
        compare(stage.implicitHeight, 8 + 3 * 44);
    }

    // A model that moves a row tells nobody: forceLayout() is for that
    function test_move() {
        const stage = createTemporaryObject(repeaterComponent, testCase.Window.contentItem) as RepeaterRail;
        testCase.polished(stage);
        stage.currentIndex = 1;
        stage.names.move(0, 1, 1);
        stage.forceLayout();
        compare(stage.itemAt(1).text, "b");
        compare(stage.currentItem.text, "b");
        compare(stage.currentIndex, 1);
        verify(stage.itemAt(1).checked && !stage.itemAt(2).checked);
        compare(rectOf(stage.itemAt(1), stage).y, 8 + 44);
        compare(rectOf(stage.itemAt(2), stage).y, 8 + 88);
        compare(stage.itemAt(1).Accessible.description, "Tab 2 of 4");
        stage.itemAt(1).forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Down);
        verify(stage.itemAt(2).activeFocus);
        compare((stage.itemAt(2) as NavigationRailDestination).text, "a");
    }

    component RepeaterRail: NavigationRail {
        id: repeaterRail

        property alias names: names

        primary: false

        NavigationRailDestination {
            text: "Before"
        }

        Repeater {
            model: ListModel {
                id: names

                ListElement {
                    name: "a"
                }

                ListElement {
                    name: "b"
                }
            }

            NavigationRailDestination {
                required property string name

                text: name
            }
        }

        NavigationRailDestination {
            text: "After"
        }
    }

    Component {
        id: badgeComponent

        Badge {
            anchors.fill: parent
            z: 1
            label: "3"

            Item {}
        }
    }

    component Stage: Item {
        id: stage

        property alias rail: rail
        property alias first: first
        property alias second: second
        property alias third: third
        readonly property Item leading: Rectangle {
            width: 56
            height: 48
        }
        readonly property Item trailing: Rectangle {
            width: 40
            height: 30
        }
        property int clicks: 0

        width: 360
        height: 500

        NavigationRail {
            id: rail

            height: 500

            NavigationRailDestination {
                id: first

                text: "Songs"
                icon.name: "library_music"
            }

            NavigationRailDestination {
                id: second

                text: "Search"
                icon.name: "search"
                selectedIcon: "manage_search"
            }

            NavigationRailDestination {
                id: third

                text: "Queue"
                icon.name: "queue_music"
                onClicked: ++stage.clicks
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: scrollBarComponent

        T.ScrollBar {}
    }

    Component {
        id: noneComponent

        NavigationRail {
            currentIndex: -1

            NavigationRailDestination {}
        }
    }

    Component {
        id: repeaterComponent

        RepeaterRail {}
    }

    name: "NavigationRail"
    when: windowShown
    width: 360
    height: 500
}
