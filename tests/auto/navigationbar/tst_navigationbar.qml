// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// NavigationBar and NavigationDestination (navigation_bar.dart,
// generated/navigation_bar_defaults_m3.g.dart), at rest: the sizes and places of the bar,
// the indicator, the icon and the label, the three label behaviors, the colors of the
// states, the choice by a tap and by the keyboard, the tooltip, the window's insets and a
// mirrored bar. The motion: tst_navigationbaranimation.cpp; assistive technology:
// tst_navigationbaraccessible.cpp.
TestCase {
    id: testCase

    function createStage(): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.Window.contentItem) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.IOS;
        stage.Theme.brightness = Theme.Light;
        testCase.polished(stage.bar);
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

    function hasIndicator(destination: NavigationDestination): bool {
        return destination.indicatorItem !== null;
    }

    // The bar and the view of its destinations are laid out
    function polished(bar: NavigationBar) {
        waitForItemPolished(bar);
        waitForItemPolished(bar.contentItem);
    }

    // also when a test has failed half way
    function cleanup() {
        setInsets(testCase.Window.contentItem, 0, 0, 0, 0);
    }

    // The Material of the height 80 (navigation_bar_defaults_m3.g.dart:13) around a Row of
    // Expanded destinations, each as wide as the others (navigation_bar.dart:306-352)
    function test_geometry() {
        const stage = createStage();
        const bar = stage.bar;
        compare(bar.barHeight, 80);
        compare(bar.implicitHeight, 80);
        compare(bar.height, 80);
        compare(bar.count, 3);
        compare(rectOf(bar.background, bar), Qt.rect(0, 0, 360, 80));
        for (let i = 0; i < 3; ++i)
            compare(rectOf(bar.itemAt(i), bar), Qt.rect(120 * i, 0, 120, 80), "destination " + i);
    }

    // The icon in the middle of the indicator's 64 x 32 (navigation_bar.dart:31-32, 480-501),
    // the label 4 below it (navigation_bar_defaults_m3.g.dart:66): with the labels shown the
    // two together are in the middle of the 80 (navigation_bar.dart:1125-1160)
    function test_places() {
        const stage = createStage();
        const bar = stage.bar;
        const first = stage.first;
        verify(first.indicatorItem);
        compare(rectOf(first.indicatorItem, first), Qt.rect(28, 14, 64, 32));
        compare(rectOf(first.iconItem, first), Qt.rect(48, 18, 24, 24));
        const label = first.labelItem as Text;
        compare(label.height, 16);
        compare(rectOf(label, first), Qt.rect((120 - label.width) / 2, 50, label.width, 16));
        verify(label.width > 20 && label.width < 120, label.width);
        // the destinations that are not selected have the same places and no indicator
        compare(stage.second.indicatorItem, null);
        compare(rectOf(stage.second.iconItem, stage.second), Qt.rect(48, 18, 24, 24));
        compare(stage.second.labelItem.y, label.y);
        // the parts are the same items while the choice changes
        bar.currentIndex = 1;
        tryVerify(() => testCase.hasIndicator(stage.second));
        compare(rectOf(stage.second.indicatorItem, stage.second), Qt.rect(28, 14, 64, 32));
    }

    // labelMedium (navigation_bar_defaults_m3.g.dart:54) in lines of its height
    function test_labelStyle() {
        const stage = createStage();
        const labelMedium = stage.Theme.textTheme.labelMedium;
        const label = stage.first.labelItem as Text;
        compare(label.font.pixelSize, labelMedium.font.pixelSize);
        compare(label.font.weight, labelMedium.font.weight);
        compare(label.font.letterSpacing, labelMedium.font.letterSpacing);
        compare(label.lineHeightMode, Text.FixedHeight);
        compare(label.lineHeight, labelMedium.pixelLineHeight);
        compare(label.text, "Songs");
    }

    // The label's text scale is clamped to 1.3 (_kMaxLabelTextScaleFactor,
    // navigation_bar.dart:33, :527-533); below that it follows Theme.textScale
    function test_labelTextScale() {
        const stage = createStage();
        stage.Theme.platform = Theme.Android;
        const label = stage.first.labelItem as Text;
        stage.Theme.textScale = 2;
        // 12 * 1.3 = 15.6, its line rounded to 21
        compare(label.font.pixelSize, 16);
        compare(label.lineHeight, 21);
        compare(label.height, 21);
        stage.Theme.textScale = 1.2;
        compare(label.font.pixelSize, 14);
        stage.Theme.textScale = 1;
        compare(label.font.pixelSize, 12);
        compare(label.lineHeight, 16);
    }

    // A label wider than its destination wraps and takes the destination's width
    // (TextWidthBasis.parent; the layout's loose constraints, navigation_bar.dart:1129-1130);
    // the two lines and the icon are in the middle together
    function test_longLabel() {
        const stage = createStage();
        stage.bar.width = 240;
        stage.third.text = "Recently played albums";
        testCase.polished(stage.bar);
        const third = stage.third;
        compare(third.width, 80);
        const label = third.labelItem as Text;
        compare(label.width, 80);
        const lines = label.lineCount;
        verify(lines >= 2, lines);
        compare(label.height, 16 * lines);
        // half of the icon box and of the label with its padding above the middle
        const iconY = 40 - (16 + (4 + 16 * lines) / 2);
        compare(third.indicatorItem, null);
        compare(rectOf(third.iconItem, third).y, iconY + 4);
        compare(rectOf(label, third), Qt.rect(0, iconY + 32 + 4, 80, 16 * lines));
    }

    // The three label behaviors at rest (navigation_bar.dart:363-380, 995-1007): the label of a
    // destination that shows none is transparent below the icon, which is in the middle
    function test_labelBehavior_data(): var {
        return [
            {
                tag: "always show",
                behavior: NavigationBar.AlwaysShow,
                selectedShown: true,
                otherShown: true
            },
            {
                tag: "always hide",
                behavior: NavigationBar.AlwaysHide,
                selectedShown: false,
                otherShown: false
            },
            {
                tag: "only show selected",
                behavior: NavigationBar.OnlyShowSelected,
                selectedShown: true,
                otherShown: false
            }
        ];
    }

    function test_labelBehavior(data: var) {
        const stage = createStage();
        compare(stage.bar.labelBehavior, NavigationBar.AlwaysShow);
        stage.bar.labelBehavior = data.behavior;
        testCase.checkLabel(stage.first, data.selectedShown);
        testCase.checkLabel(stage.second, data.otherShown);
    }

    function checkLabel(destination: NavigationDestination, shown: bool) {
        const iconBoxY = shown ? 14 : 24;
        compare(rectOf(destination.iconItem, destination).y, iconBoxY + 4, destination.text);
        compare(rectOf(destination.labelItem, destination).y, iconBoxY + 32 + 4, destination.text);
        compare(destination.labelItem.opacity, shown ? 1 : 0, destination.text);
        // the label stays in the layout and for assistive technology (navigation_bar.dart:963)
        verify(destination.labelItem.visible);
    }

    // surfaceContainer (navigation_bar_defaults_m3.g.dart:23) without a shadow or a tint
    // (:26, :29); the indicator secondaryContainer (:46); the icons onSecondaryContainer and
    // onSurfaceVariant (:32-43), the labels onSurface and onSurfaceVariant (:52-63); a
    // disabled destination's onSurfaceVariant at 0.38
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
        const stage = createStage();
        stage.Theme.brightness = data.brightness;
        const colors = stage.Theme.colorScheme;
        const fill = stage.bar.background as Rectangle;
        verify(Qt.colorEqual(fill.color, colors.surfaceContainer), fill.color);
        verify(Qt.colorEqual(stage.bar.backgroundColor, colors.surfaceContainer));
        verify(Qt.colorEqual((stage.first.indicatorItem as Rectangle).color, colors.secondaryContainer));
        verify(Qt.colorEqual((stage.first.iconItem as Icon).color, colors.onSecondaryContainer));
        verify(Qt.colorEqual((stage.first.labelItem as Text).color, colors.onSurface));
        verify(Qt.colorEqual((stage.second.iconItem as Icon).color, colors.onSurfaceVariant));
        verify(Qt.colorEqual((stage.second.labelItem as Text).color, colors.onSurfaceVariant));
        const disabled = testCase.withOpacity(colors.onSurfaceVariant, 0.38);
        stage.second.enabled = false;
        verify(Qt.colorEqual((stage.second.iconItem as Icon).color, disabled));
        verify(testCase.sameColor((stage.second.labelItem as Text).color, disabled));
        // a disabled destination that is selected keeps its indicator
        stage.first.enabled = false;
        verify(stage.first.indicatorItem);
        verify(Qt.colorEqual((stage.first.iconItem as Icon).color, disabled));
        verify(testCase.sameColor((stage.first.labelItem as Text).color, disabled));
    }

    // The app's colors (navigation_bar.dart:179, 216)
    function test_ownColors() {
        const stage = createStage();
        stage.bar.backgroundColor = "#00ff00";
        stage.bar.indicatorColor = "#ff0000";
        verify(Qt.colorEqual((stage.bar.background as Rectangle).color, "#00ff00"));
        verify(Qt.colorEqual((stage.first.indicatorItem as Rectangle).color, "#ff0000"));
        stage.Theme.brightness = Theme.Dark;
        verify(Qt.colorEqual((stage.bar.background as Rectangle).color, "#00ff00"));
    }

    // The properties are named as the source's arguments (navigation_bar.dart:179); what the
    // destinations ask their bar is not theirs to show
    function test_names() {
        const stage = createStage();
        verify("backgroundColor" in stage.bar);
        verify(!("color" in stage.bar));
        for (const name of ["bar", "barMirrored", "focusBeside"])
            verify(!(name in stage.first), name);
    }

    // selectedIcon while selected, else icon (navigation_bar.dart:471-499)
    function test_selectedIcon() {
        const stage = createStage();
        compare((stage.first.iconItem as Icon).name, "library_music");
        compare((stage.second.iconItem as Icon).name, "search");
        stage.bar.currentIndex = 1;
        compare((stage.first.iconItem as Icon).name, "library_music");
        compare((stage.second.iconItem as Icon).name, "manage_search");
        compare((stage.first.iconItem as Icon).size, 24);
    }

    // A tap anywhere on a destination chooses it (navigation_bar.dart:621-627)
    function test_tap() {
        const stage = createStage();
        mouseClick(stage.third, 10, 75);
        compare(stage.bar.currentIndex, 2);
        compare(stage.clicks, 1);
        verify(stage.third.checked);
        verify(!stage.first.checked);
        // a finger
        const touch = touchEvent(stage.bar);
        touch.press(0, stage.bar, 130, 20).commit();
        touch.release(0, stage.bar, 130, 20).commit();
        compare(stage.bar.currentIndex, 1);
        // a disabled one takes no tap (onTap null, navigation_bar.dart:627)
        stage.third.enabled = false;
        mouseClick(stage.third);
        compare(stage.bar.currentIndex, 1);
    }

    // Every destination is a focus stop; the arrow keys move the focus and choose nothing,
    // Space, Return and Enter choose (flutter 3.47.9: widgets/app.dart:1265-1282)
    function test_keyboard() {
        const stage = createStage();
        stage.first.forceActiveFocus(Qt.TabFocusReason);
        verify(stage.first.visualFocus);
        keyClick(Qt.Key_Right);
        verify(stage.second.activeFocus);
        compare(stage.bar.currentIndex, 0);
        keyClick(Qt.Key_Space);
        compare(stage.bar.currentIndex, 1);
        keyClick(Qt.Key_Right);
        verify(stage.third.activeFocus);
        keyClick(Qt.Key_Return);
        compare(stage.bar.currentIndex, 2);
        // beyond the last one the key stays unused
        keyClick(Qt.Key_Right);
        verify(stage.third.activeFocus);
        keyClick(Qt.Key_Left);
        keyClick(Qt.Key_Left);
        verify(stage.first.activeFocus);
        keyClick(Qt.Key_Enter);
        compare(stage.bar.currentIndex, 0);
        // a disabled destination takes no focus and is passed over
        stage.second.enabled = false;
        keyClick(Qt.Key_Right);
        verify(stage.third.activeFocus);
        // a click or a tap gives no focus (the InkResponse takes none, ink_well.dart): it stays
        // where it was
        mouseClick(stage.first);
        compare(stage.bar.currentIndex, 0);
        verify(!stage.first.activeFocus);
        verify(stage.third.activeFocus);
        stage.third.focus = false;
        const touch = touchEvent(stage.bar);
        touch.press(0, stage.bar, 300, 40).commit();
        touch.release(0, stage.bar, 300, 40).commit();
        compare(stage.bar.currentIndex, 2);
        verify(!stage.third.activeFocus);
    }

    // A bar that a Loader makes asynchronously, over several frames, shows its choice at once
    // as every bar does (navigation_bar.dart:1280-1286): the indicator in its whole width and
    // the label shown
    function test_asynchronousLoader() {
        const loader = createTemporaryObject(loaderComponent, testCase) as Loader;
        verify(loader);
        tryCompare(loader, "status", Loader.Ready);
        const bar = loader.item as NavigationBar;
        verify(bar);
        const chosen = bar.itemAt(2) as NavigationDestination;
        verify(chosen.indicatorItem);
        compare(chosen.indicatorItem.mapToItem(chosen, 64, 0).x - chosen.indicatorItem.mapToItem(chosen, 0, 0).x, 64);
        compare(chosen.labelItem.opacity, 1);
        const other = bar.itemAt(0) as NavigationDestination;
        compare(other.indicatorItem, null);
        compare(other.labelItem.opacity, 0);
    }

    // Right to left: the first destination at the right, and the arrow keys by the places
    function test_mirrored() {
        const stage = createStage();
        stage.bar.LayoutMirroring.enabled = true;
        testCase.polished(stage.bar);
        compare(rectOf(stage.first, stage.bar), Qt.rect(240, 0, 120, 80));
        compare(rectOf(stage.third, stage.bar), Qt.rect(0, 0, 120, 80));
        compare(rectOf(stage.first.indicatorItem, stage.first), Qt.rect(28, 14, 64, 32));
        stage.first.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Left);
        verify(stage.second.activeFocus);
    }

    // The tooltip of the label (navigation_bar.dart:619-620, 1076-1082): 42 from the middle,
    // above, and not for assistive technology; tooltip is the label unless the app gives
    // another one, and none with an empty one (:432-438)
    function test_tooltip() {
        const stage = createStage();
        const second = stage.second;
        let holder = null;
        for (let i = 0; i < second.data.length; ++i) {
            if (second.data[i] instanceof AttachedTooltip)
                holder = second.data[i] as AttachedTooltip;
        }
        verify(holder);
        compare(holder.message, "Search");
        compare(holder.verticalOffset, 42);
        compare(holder.preferBelow, false);
        compare(holder.excludeFromSemantics, true);
        second.tooltip = "Search the library";
        compare(holder.message, "Search the library");
        mouseMove(second, 60, 40);
        verify(holder.tooltip);
        compare(holder.tooltip.verticalOffset, 42);
        compare(holder.tooltip.preferBelow, false);
        tryCompare(holder.tooltip, "opened", true);
        mouseMove(stage, 300, 10);
        tryCompare(holder.tooltip, "visible", false);
        second.tooltip = "";
        compare(holder.message, "");
    }

    // The SafeArea lies around the 80 (navigation_bar.dart:306-319): the insets at the
    // bottom, the left and the right, not the one at the top (the Scaffold takes it away,
    // scaffold.dart:3350-3361); the color reaches under them
    function test_insets() {
        const stage = createStage();
        const bar = stage.bar;
        setInsets(testCase.Window.contentItem, 20, 24, 10, 34);
        testCase.polished(bar);
        compare(bar.implicitHeight, 80 + 34);
        compare(bar.height, 80 + 34);
        compare(rectOf(bar.background, bar), Qt.rect(0, 0, 360, 114));
        compare(rectOf(stage.first, bar), Qt.rect(20, 0, 110, 80));
        compare(rectOf(stage.third, bar), Qt.rect(240, 0, 110, 80));
        bar.primary = false;
        testCase.polished(bar);
        compare(bar.height, 80);
        compare(rectOf(stage.first, bar), Qt.rect(0, 0, 120, 80));
        bar.primary = true;
        setInsets(testCase.Window.contentItem, 0, 0, 0, 0);
        testCase.polished(bar);
        compare(bar.height, 80);
    }

    // The height an app gives (navigation_bar.dart:238): the destinations have it
    function test_barHeight() {
        const stage = createStage();
        stage.bar.barHeight = 64;
        testCase.polished(stage.bar);
        compare(stage.bar.height, 64);
        compare(stage.first.height, 64);
        compare(rectOf(stage.first.indicatorItem, stage.first), Qt.rect(28, 6, 64, 32));
    }

    // The bar as the footer of a window
    function test_footerOfAWindow() {
        const window = createTemporaryObject(windowComponent, testCase) as FooterWindow;
        verify(window);
        tryVerify(() => testCase.isExposed(window));
        compare(rectOf(window.bar, window.root), Qt.rect(0, 320, 360, 80));
        compare(window.contentItem.height, 320);
    }

    function isExposed(window: FooterWindow): bool {
        return window.visible && window.root.height === 400;
    }

    // Destinations that join and leave
    function test_dynamic() {
        const stage = createStage();
        const destination = createTemporaryObject(destinationComponent, null) as NavigationDestination;
        stage.bar.addItem(destination);
        testCase.polished(stage.bar);
        compare(stage.bar.count, 4);
        compare(rectOf(destination, stage.bar), Qt.rect(270, 0, 90, 80));
        compare(rectOf(destination.iconItem, destination), Qt.rect(33, 18, 24, 24));
        stage.bar.currentIndex = 3;
        tryVerify(() => testCase.hasIndicator(destination));
        stage.bar.removeItem(destination);
        testCase.polished(stage.bar);
        compare(rectOf(stage.third, stage.bar), Qt.rect(240, 0, 120, 80));
    }

    component Stage: Item {
        id: stage

        property alias bar: bar
        property alias first: first
        property alias second: second
        property alias third: third
        property int clicks: 0

        width: 360
        height: 300

        NavigationBar {
            id: bar

            anchors.bottom: parent.bottom
            width: parent.width

            NavigationDestination {
                id: first

                text: "Songs"
                icon.name: "library_music"
            }

            NavigationDestination {
                id: second

                text: "Search"
                icon.name: "search"
                selectedIcon: "manage_search"
            }

            NavigationDestination {
                id: third

                text: "Queue"
                icon.name: "queue_music"
                onClicked: ++stage.clicks
            }
        }
    }

    component FooterWindow: ApplicationWindow {
        id: footerWindow

        property alias bar: windowBar
        readonly property Item root: windowBar.Window.contentItem

        width: 360
        height: 400
        visible: true

        footer: NavigationBar {
            id: windowBar

            NavigationDestination {
                text: "Songs"
                icon.name: "library_music"
            }

            NavigationDestination {
                text: "Search"
                icon.name: "search"
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: windowComponent

        FooterWindow {}
    }

    Component {
        id: loaderComponent

        Loader {
            width: 360
            asynchronous: true

            sourceComponent: NavigationBar {
                width: 360
                currentIndex: 2
                labelBehavior: NavigationBar.OnlyShowSelected

                NavigationDestination {
                    text: "Songs"
                    icon.name: "library_music"
                }

                NavigationDestination {
                    text: "Search"
                    icon.name: "search"
                }

                NavigationDestination {
                    text: "Queue"
                    icon.name: "queue_music"
                }
            }
        }
    }

    Component {
        id: destinationComponent

        NavigationDestination {
            text: "Settings"
            icon.name: "settings"
        }
    }

    name: "NavigationBar"
    when: windowShown
    width: 360
    height: 400
}
