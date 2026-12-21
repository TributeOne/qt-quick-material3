// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The tooltips of the components that have one in the source: IconButton.tooltip
// (icon_button.dart:570-574, 835; button_style_button.dart:602-603), PopupMenuButton with
// "Show menu" by default (popup_menu.dart:1832; material_localizations.dart:1110),
// BackButton and CloseButton with "Back" and "Close" (action_buttons.dart:54, 199-202,
// 268-271; material_localizations.dart:1077, 1083) and ButtonSegment.tooltip
// (segmented_button.dart:63, 647-648). A mouse that rests on the control shows it; what
// assistive technology gets of it is in tst_tooltipaccessible.cpp.
TestCase {
    id: testCase

    name: "TooltipWiring"
    when: windowShown
    width: 360
    height: 240

    function cleanup() {
        mouseMove(testCase, 1, 1);
    }

    component Stage: Item {
        width: 360
        height: 240
        Theme.platform: Theme.MacOS
    }

    function createStage(): Stage {
        return createTemporaryObject(stageComponent, testCase.parent) as Stage;
    }

    // What holds the tooltip of an item, among its data
    function holderOf(item: Item): AttachedTooltip {
        for (let i = 0; i < item.data.length; ++i) {
            if (item.data[i] instanceof AttachedTooltip)
                return item.data[i] as AttachedTooltip;
        }
        return null;
    }

    // The tooltip of an item, null while it was never needed
    function tooltipOf(item: Item): Tooltip {
        return holderOf(item)?.tooltip ?? null;
    }

    function hoverShows(control: Item, message: string) {
        verify(holderOf(control));
        compare(tooltipOf(control), null, "made only when it is needed");
        mouseMove(control, control.width / 2, control.height / 2);
        const tooltip = tooltipOf(control);
        verify(tooltip, "a tooltip");
        compare(tooltip.message, message);
        compare(tooltip.target, control);
        tryCompare(tooltip, "opened", true);
        compare((tooltip.labelItem as Text).text, message);
    }

    function test_iconButton() {
        const button = createTemporaryObject(iconButtonComponent, createStage(), {
            "x": 100,
            "y": 40
        }) as IconButton;
        compare(button.tooltip, "");
        mouseMove(button, 10, 10);
        wait(50);
        compare(tooltipOf(button), null, "none without a message");
        compare(holderOf(button).watchers, null);
        mouseMove(testCase, 1, 1);
        button.tooltip = "Settings";
        hoverShows(button, "Settings");
    }

    // The finger that the tooltip is made for has its long press, 500 ms from its press, and
    // the button is not clicked; a short tap clicks it and shows nothing
    function test_firstLongPress() {
        const stage = createStage();
        const button = createTemporaryObject(iconButtonComponent, stage, {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        }) as IconButton;
        clickSpy.target = button;
        clickSpy.clear();
        const touch = touchEvent(button);
        touch.press(0, button, 10, 10).commit();
        wait(300);
        verify(!tooltipOf(button).visible, "not before the long press");
        tryCompare(tooltipOf(button), "opened", true, 1000);
        touch.release(0, button, 10, 10).commit();
        compare(clickSpy.count, 0);
        tryCompare(tooltipOf(button), "visible", false, 3000);
        touch.press(0, button, 10, 10).commit();
        touch.release(0, button, 10, 10).commit();
        compare(clickSpy.count, 1);
        wait(600);
        verify(!tooltipOf(button).visible);

        // a short tap as the first pointer of all
        const other = createTemporaryObject(iconButtonComponent, stage, {
            "x": 200,
            "y": 40,
            "tooltip": "Other"
        }) as IconButton;
        clickSpy.target = other;
        clickSpy.clear();
        touch.press(0, other, 10, 10).commit();
        touch.release(0, other, 10, 10).commit();
        compare(clickSpy.count, 1);
        wait(600);
        verify(!tooltipOf(other).visible);
    }

    // The tooltip is the name of a button without text, and its description beside one
    function test_iconButtonName() {
        const button = createTemporaryObject(iconButtonComponent, createStage(), {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        }) as IconButton;
        compare(button.Accessible.name, "Settings");
        compare(button.Accessible.description, "");
        button.text = "Preferences";
        compare(button.Accessible.name, "Preferences");
        compare(button.Accessible.description, "Settings");
    }

    function test_popupMenuButton() {
        const stage = createStage();
        const plain = createTemporaryObject(menuButtonComponent, stage, {
            "x": 40,
            "y": 40
        }) as PopupMenuButton;
        compare(plain.tooltip, "Show menu");
        hoverShows(plain, "Show menu");
        compare(plain.Accessible.name, "Show menu");
        const more = createTemporaryObject(menuButtonComponent, stage, {
            "x": 200,
            "y": 40,
            "tooltip": "More"
        }) as PopupMenuButton;
        hoverShows(more, "More");
        compare(more.Accessible.name, "More");
    }

    function test_backAndClose() {
        const stage = createStage();
        const back = createTemporaryObject(backComponent, stage, {
            "x": 40,
            "y": 40
        }) as BackButton;
        compare(back.tooltip, "Back");
        hoverShows(back, "Back");
        compare(back.Accessible.name, "Back");
        const close = createTemporaryObject(closeComponent, stage, {
            "x": 200,
            "y": 40
        }) as CloseButton;
        compare(close.tooltip, "Close");
        hoverShows(close, "Close");
        compare(close.Accessible.name, "Close");
    }

    // The bar's own back button has the tooltip too
    function test_appBarBackButton() {
        const bar = createTemporaryObject(appBarComponent, createStage()) as AppBar;
        const back = bar.leadingItem as BackButton;
        verify(back);
        hoverShows(back, "Back");
    }

    // A segment with a tooltip shows it while the mouse is on that segment; one without
    // shows none. The tooltip is the description of the segment, whose name is its label;
    // a segment without a label is named by it.
    function test_segment() {
        const button = createTemporaryObject(segmentedComponent, createStage(), {
            "x": 20,
            "y": 40
        }) as SegmentedButton;
        const first = button.itemAt(0);
        const second = button.itemAt(1);
        hoverShows(first, "Days of the week");
        compare(first.Accessible.description, "Days of the week");
        mouseMove(second, second.width / 2, second.height / 2);
        wait(50);
        compare(tooltipOf(second), null);
        compare(second.Accessible.description, "");
        // a segment without a label shows its tooltip too, which is then its name and not
        // its description (segmentedbutton/tst_accessible.cpp)
        const third = button.itemAt(2);
        hoverShows(third, "The whole year");
        compare(third.Accessible.name, "The whole year");
        compare(third.Accessible.description, "");
    }

    SignalSpy {
        id: clickSpy

        signalName: "clicked"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: iconButtonComponent

        IconButton {
            icon.name: "settings"
        }
    }

    Component {
        id: menuButtonComponent

        PopupMenuButton {
            MenuItem {
                text: "Rename"
            }
        }
    }

    Component {
        id: backComponent

        BackButton {}
    }

    Component {
        id: closeComponent

        CloseButton {}
    }

    Component {
        id: appBarComponent

        AppBar {
            width: 360
            title: "Title"
            canPop: true
        }
    }

    Component {
        id: segmentedComponent

        SegmentedButton {
            selected: [0]

            ButtonSegment {
                label: "Week"
                tooltip: "Days of the week"
            }

            ButtonSegment {
                label: "Month"
            }

            ButtonSegment {
                iconName: "calendar_month"
                tooltip: "The whole year"
            }
        }
    }
}
