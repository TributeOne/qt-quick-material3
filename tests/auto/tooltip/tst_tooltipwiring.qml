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

    // The Tooltip an item holds among its data
    function tooltipOf(item: Item): Tooltip {
        for (let i = 0; i < item.data.length; ++i) {
            if (item.data[i] instanceof Tooltip)
                return item.data[i] as Tooltip;
        }
        return null;
    }

    function hoverShows(control: Item, message: string) {
        const tooltip = tooltipOf(control);
        verify(tooltip, "a tooltip");
        compare(tooltip.message, message);
        compare(tooltip.target, control);
        mouseMove(control, control.width / 2, control.height / 2);
        tryCompare(tooltip, "opened", true);
        compare((tooltip.labelItem as Text).text, message);
    }

    function test_iconButton() {
        const button = createTemporaryObject(iconButtonComponent, createStage(), {
            "x": 100,
            "y": 40
        }) as IconButton;
        compare(button.tooltip, "");
        verify(!tooltipOf(button) || tooltipOf(button).message === "", "no message by default");
        button.tooltip = "Settings";
        hoverShows(button, "Settings");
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
    // shows none. The tooltip is the description of the segment, whose name is its label.
    function test_segment() {
        const button = createTemporaryObject(segmentedComponent, createStage(), {
            "x": 20,
            "y": 40
        }) as SegmentedButton;
        const first = button.itemAt(0);
        const second = button.itemAt(1);
        hoverShows(first, "Days of the week");
        compare(first.Accessible.description, "Days of the week");
        const none = tooltipOf(second);
        verify(!none || none.message === "");
        mouseMove(second, second.width / 2, second.height / 2);
        wait(50);
        verify(!none || !none.visible);
        compare(second.Accessible.description, "");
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
        }
    }
}
