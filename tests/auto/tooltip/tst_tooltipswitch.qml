// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Theme.tooltips, the switch for an app on a phone: off on an ancestor, no mouse and no
// finger shows a tooltip, for a button's tooltip (AttachedTooltip), a Tooltip an app
// declares and the toolkit's own (BackButton, NavigationDestination); the tooltip of a button
// is never made, a long press is the button's, held and released, and the message stays the
// description for assistive technology. On again, the tooltips show again; turned off while
// one is shown, it hides. Tooltip.open() shows it also while the switch is off.
TestCase {
    id: testCase

    name: "TooltipSwitch"
    when: windowShown
    width: 360
    height: 240

    // A press in a real window is given up when another application becomes active
    // meanwhile (as in tst_tooltip.qml); offscreen it stays active
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function cleanup() {
        // Qt Quick hovers what lies where it last saw a pointer: park it in a corner
        // where no test puts a target
        mouseMove(testCase, 1, 1);
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    component Stage: Item {
        width: 360
        height: 240
        Theme.platform: Theme.MacOS
    }

    // A target of 40 x 40 with a Tooltip of its own
    component Target: Rectangle {
        property alias tooltip: tip

        width: 40
        height: 40
        color: "transparent"

        Tooltip {
            id: tip

            message: "Remind me in an hour"
        }
    }

    // A stage whose tooltips are off, or on where on is true
    function createStage(on: bool): Stage {
        // not in the test case, which is hidden: a hidden item gets no pointer
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        if (!on)
            stage.Theme.tooltips = false;
        return stage;
    }

    function createButton(stage: Stage, properties: var): IconButton {
        const button = createTemporaryObject(iconButtonComponent, stage, properties) as IconButton;
        verify(button);
        return button;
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

    // A mouse rests on the item and a finger is held on it past the long press: no tooltip
    // is made for either
    function pointersMakeNone(item: Item) {
        const holder = holderOf(item);
        verify(holder, "a holder");
        verify(holder.watchers, "the watchers, which describe the item");
        compare(holder.watchers.watching, false);
        mouseMove(item, item.width / 2, item.height / 2);
        wait(200);
        compare(holder.tooltip, null, "none for the mouse");
        mouseMove(testCase, 1, 1);
        const touch = touchEvent(item);
        touch.press(0, item, item.width / 2, item.height / 2).commit();
        testCase.skipIfActivationLost();
        wait(700);
        compare(holder.tooltip, null, "none for the finger");
        touch.release(0, item, item.width / 2, item.height / 2).commit();
        testCase.skipIfActivationLost();
    }

    function test_onByDefault() {
        const stage = createStage(true);
        compare(stage.Theme.tooltips, true);
        const button = createButton(stage, {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        });
        compare(button.Theme.tooltips, true);
        compare(holderOf(button).watchers.watching, true);
        mouseMove(button, 10, 10);
        tryVerify(() => tooltipOf(button) !== null, 1000, "a tooltip");
        tryCompare(tooltipOf(button), "opened", true);
    }

    // A button's tooltip is never made, and its message stays its name or its description
    function test_buttonMakesNone() {
        const stage = createStage(false);
        const button = createButton(stage, {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        });
        compare(button.Theme.tooltips, false);
        pointersMakeNone(button);
        compare(button.Accessible.name, "Settings");
        button.text = "Preferences";
        compare(button.Accessible.name, "Preferences");
        compare(button.Accessible.description, "Settings");
    }

    // A Tooltip that an app declares: no pointer shows it, the message stays the target's
    // description, and open() shows it
    function test_ownTooltip() {
        const stage = createStage(false);
        const target = createTemporaryObject(targetComponent, stage, {
            "x": 100,
            "y": 40
        }) as Target;
        verify(target);
        const tip = target.tooltip;
        compare(tip.Theme.tooltips, false);
        compare(target.Accessible.description, "Remind me in an hour");
        mouseMove(target, 20, 20);
        wait(200);
        verify(!tip.visible, "not for the mouse");
        mouseMove(testCase, 1, 1);
        const touch = touchEvent(target);
        touch.press(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        wait(700);
        verify(!tip.visible, "not for the finger");
        touch.release(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        wait(50);
        verify(!tip.visible);
        compare(target.Accessible.description, "Remind me in an hour");

        tip.open();
        tryCompare(tip, "opened", true);
        tip.close();
        tryCompare(tip, "visible", false);
    }

    // The toolkit's own tooltips: a BackButton's and a NavigationDestination's
    function test_toolkitDefaults() {
        const stage = createStage(false);
        const back = createTemporaryObject(backComponent, stage, {
            "x": 40,
            "y": 40
        }) as BackButton;
        verify(back);
        compare(back.tooltip, "Back");
        pointersMakeNone(back);
        compare(back.Accessible.name, "Back");

        const bar = createTemporaryObject(barComponent, stage, {
            "y": 120
        }) as NavigationBar;
        verify(bar);
        waitForItemPolished(bar);
        const destination = bar.itemAt(1) as NavigationDestination;
        verify(destination);
        compare(destination.tooltip, "Search");
        pointersMakeNone(destination);
    }

    // A finger held on the button is its own: held (pressAndHold) and released, not canceled.
    // With the tooltips on, the long press shows the tooltip and takes the press instead: no
    // click, and the button is not down after the lift (as in tst_tooltip.qml).
    function test_longPressIsTheButtons() {
        const stage = createStage(false);
        const button = createButton(stage, {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        });
        for (const spy of [pressedSpy, heldSpy, releasedSpy, canceledSpy, clickSpy]) {
            spy.target = button;
            spy.clear();
        }
        const touch = touchEvent(button);
        touch.press(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        compare(pressedSpy.count, 1);
        tryCompare(heldSpy, "count", 1, 3000);
        verify(button.down, "still pressed");
        compare(tooltipOf(button), null);
        touch.release(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        compare(releasedSpy.count, 1);
        compare(canceledSpy.count, 0);
        verify(!button.down);
        // a tap clicks it
        touch.press(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        touch.release(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
        compare(canceledSpy.count, 0);

        stage.Theme.tooltips = true;
        for (const spy of [pressedSpy, heldSpy, releasedSpy, canceledSpy, clickSpy])
            spy.clear();
        touch.press(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        tryVerify(() => tooltipOf(button) !== null, 1000, "made for the finger");
        tryCompare(tooltipOf(button), "opened", true, 1000);
        touch.release(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        // A known fault of the style, at 6916ad90 already and not a part of this switch: with
        // the tooltips on, the first long press on an IconButton whose tooltip is not made yet
        // (no pointer came before) shows the tooltip and still clicks the button at the lift.
        // To see it: a new IconButton with a tooltip, a finger held until the tooltip opens,
        // then lifted: one click. This check turns into a reminder once it is fixed.
        expectFailContinue("", "known fault: the first long press that makes the tooltip still clicks");
        compare(clickSpy.count, 0, "the long press did not click");
        verify(!button.down, "the long press canceled the press of the button");
        tryCompare(tooltipOf(button), "visible", false, 3000);
    }

    // On again, the mouse and the finger show the tooltip again
    function test_onAgain() {
        const stage = createStage(false);
        const button = createButton(stage, {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        });
        const target = createTemporaryObject(targetComponent, stage, {
            "x": 200,
            "y": 40
        }) as Target;
        verify(target);
        mouseMove(button, 10, 10);
        wait(100);
        compare(tooltipOf(button), null);
        mouseMove(testCase, 1, 1);

        stage.Theme.tooltips = true;
        compare(holderOf(button).watchers.watching, true);
        mouseMove(button, 10, 10);
        tryVerify(() => tooltipOf(button) !== null, 1000, "made for the mouse");
        tryCompare(tooltipOf(button), "opened", true);
        mouseMove(testCase, 1, 1);
        tryCompare(tooltipOf(button), "visible", false);

        mouseMove(target, 20, 20);
        tryCompare(target.tooltip, "opened", true);
        mouseMove(testCase, 1, 1);
        tryCompare(target.tooltip, "visible", false);
        const touch = touchEvent(target);
        touch.press(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        tryCompare(target.tooltip, "opened", true, 1000);
        touch.release(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        tryCompare(target.tooltip, "visible", false, 3000);
    }

    // Turned off while a tooltip is shown, it hides: one the mouse keeps, one a finger keeps,
    // one opened by open()
    function test_offWhileShown() {
        const stage = createStage(true);
        const button = createButton(stage, {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        });
        mouseMove(button, 10, 10);
        tryVerify(() => tooltipOf(button) !== null, 1000, "a tooltip");
        tryCompare(tooltipOf(button), "opened", true);
        stage.Theme.tooltips = false;
        tryCompare(tooltipOf(button), "visible", false, 500);
        mouseMove(button, 12, 12);
        wait(200);
        verify(!tooltipOf(button).visible, "the mouse over it shows it no more");
        mouseMove(testCase, 1, 1);

        stage.Theme.tooltips = true;
        const target = createTemporaryObject(targetComponent, stage, {
            "x": 200,
            "y": 40
        }) as Target;
        verify(target);
        const touch = touchEvent(target);
        touch.press(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        tryCompare(target.tooltip, "opened", true, 1000);
        stage.Theme.tooltips = false;
        tryCompare(target.tooltip, "visible", false, 500);
        touch.release(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        wait(50);
        verify(!target.tooltip.visible);
        compare(target.tooltip.watchers.touchActive, false, "the finger that was held is gone");

        // a long press that is counting when the switch goes off shows nothing
        stage.Theme.tooltips = true;
        touch.press(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        wait(200);
        stage.Theme.tooltips = false;
        wait(500);
        verify(!target.tooltip.visible);
        touch.release(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        compare(target.tooltip.watchers.touchActive, false);

        // and the next long press, on again, shows it
        stage.Theme.tooltips = true;
        touch.press(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        tryCompare(target.tooltip, "opened", true, 1000);
        touch.release(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        tryCompare(target.tooltip, "visible", false, 3000);

        stage.Theme.tooltips = true;
        target.tooltip.open();
        tryCompare(target.tooltip, "opened", true);
        stage.Theme.tooltips = false;
        tryCompare(target.tooltip, "visible", false, 500);
    }

    // Turned off while a finger holds a long press that showed the tooltip: the press stays
    // the tooltip's until the finger is lifted, so the button is not clicked then, and the
    // finger is watched no more after the lift
    function test_offDuringAShownLongPress() {
        const stage = createStage(true);
        const button = createButton(stage, {
            "x": 100,
            "y": 40,
            "tooltip": "Settings"
        });
        clickSpy.target = button;
        clickSpy.clear();
        const touch = touchEvent(button);
        touch.press(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        tryVerify(() => tooltipOf(button) !== null, 1000, "made for the finger");
        tryCompare(tooltipOf(button), "opened", true, 1000);
        stage.Theme.tooltips = false;
        tryCompare(tooltipOf(button), "visible", false, 500);
        touch.release(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 0, "the long press took the press");
        verify(!button.down);
        compare(holderOf(button).watchers.touchActive, false, "the finger is gone");

        // the next tap is the button's
        touch.press(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        touch.release(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
    }

    SignalSpy {
        id: pressedSpy

        signalName: "pressed"
    }

    SignalSpy {
        id: heldSpy

        signalName: "pressAndHold"
    }

    SignalSpy {
        id: releasedSpy

        signalName: "released"
    }

    SignalSpy {
        id: canceledSpy

        signalName: "canceled"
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
        id: targetComponent

        Target {}
    }

    Component {
        id: iconButtonComponent

        IconButton {
            icon.name: "settings"
        }
    }

    Component {
        id: backComponent

        BackButton {}
    }

    Component {
        id: barComponent

        NavigationBar {
            width: 360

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
}
