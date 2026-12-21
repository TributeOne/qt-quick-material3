// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import QtQuick.Templates as T
import Material3

// The Tooltip: its look per platform and brightness (tooltip.dart:492-578), its place by
// the source's rule (tooltip.dart:517-538; flutter 3.47.9: painting/geometry.dart:41-67),
// what shows and hides it (flutter 3.47.9: widgets/raw_tooltip.dart:586-769): the mouse,
// a long press or a tap of a finger, a press anywhere else, Escape
// (flutter 3.47.9: widgets/app.dart:1781-1791), one at a time, and its message for
// assistive technology. The moments of the fade and the waits are in
// tst_tooltipanimation.cpp, on a clock of the test's own; here waits are real time.
//
// The window is 360 x 240. Keyboard: Escape is sent to the window's focus item, so the
// test does not depend on the full keyboard access of macOS.
TestCase {
    id: testCase

    name: "Tooltip"
    when: windowShown
    width: 360
    height: 240

    // A press in a real window is given up when another application becomes active
    // meanwhile (as in tests/auto/ink/tst_hoversensor.qml); offscreen it stays active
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
        id: stage

        property int presses: 0

        width: 360
        height: 240
        Theme.brightness: Theme.Light
        Theme.platform: Theme.MacOS

        MouseArea {
            anchors.fill: parent
            onPressed: ++stage.presses
        }
    }

    // A target of 40 x 40, the size of an icon button, with its tooltip
    component Target: Rectangle {
        id: target

        property alias tooltip: tip

        width: 40
        height: 40
        color: "transparent"

        Tooltip {
            id: tip

            message: "Settings"
        }
    }

    // A button with its tooltip
    component TooltipButton: TextButton {
        property alias tooltip: tip

        text: "Later"

        Tooltip {
            id: tip

            message: "Later by 0.5 s"
        }
    }

    // An item that takes Escape while it has the focus
    component EscapeTaker: Item {
        id: taker

        property int escapes: 0

        width: 10
        height: 10
        Keys.onEscapePressed: event => {
            ++taker.escapes;
            event.accepted = true;
        }
    }

    function createStage(): Stage {
        return createTemporaryObject(stageComponent, testCase.parent) as Stage;
    }

    // A target whose center is at (centerX, centerY) of the stage
    function createTarget(stage: Item, centerX: real, centerY: real): Target {
        const target = createTemporaryObject(targetComponent, stage, {
            "x": centerX - 20,
            "y": centerY - 20
        }) as Target;
        verify(target);
        return target;
    }

    function showNow(tooltip: Tooltip) {
        tooltip.open();
        tryCompare(tooltip, "opened", true);
    }

    // The box of an item in the window
    function box(item: Item): rect {
        return item.mapToItem(null, Qt.rect(0, 0, item.width, item.height));
    }

    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(sameColor(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    function test_defaults() {
        const target = createTarget(createStage(), 180, 50);
        const tooltip = target.tooltip;
        compare(tooltip.target, target, "the target is the parent");
        compare(tooltip.waitDuration, 0); // tooltip.dart:431
        compare(tooltip.showDuration, 1500); // tooltip.dart:429
        compare(tooltip.exitDuration, 100); // tooltip.dart:430
        compare(tooltip.preferBelow, true); // tooltip.dart:427
        compare(tooltip.verticalOffset, 24); // tooltip.dart:426
        compare(tooltip.triggerMode, Tooltip.LongPress); // tooltip.dart:433
        compare(tooltip.excludeFromSemantics, false); // tooltip.dart:432
        compare(tooltip.enableTapToDismiss, true); // tooltip.dart:155
        compare(tooltip.popupType, T.Popup.Item);
        compare(tooltip.modal, false);
        compare(tooltip.focus, false);
        compare(tooltip.closePolicy, T.Popup.NoAutoClose);
        verify(!tooltip.visible);
    }

    function test_look_data(): list<var> {
        // tooltip.dart:492-515 (heights, paddings, font sizes) and 548-581 (colors). The
        // line is bodyMedium's multiple 20/14 of the font size, rounded (Label.qml): 17 for
        // 12, 20 for 14. The box is at least the minimum height, the line in its middle.
        return [
            {
                "tag": "macos light",
                "platform": Theme.MacOS,
                "dark": false,
                "fill": "#e6616161",
                "text": "#ffffffff",
                "fontSize": 12,
                "line": 17,
                "padding": 8,
                "height": 25,
                "labelTop": 4
            },
            {
                "tag": "macos dark",
                "platform": Theme.MacOS,
                "dark": true,
                "fill": "#e6ffffff",
                "text": "#ff000000",
                "fontSize": 12,
                "line": 17,
                "padding": 8,
                "height": 25,
                "labelTop": 4
            },
            {
                "tag": "ios light",
                "platform": Theme.IOS,
                "dark": false,
                "fill": "#e6616161",
                "text": "#ffffffff",
                "fontSize": 14,
                "line": 20,
                "padding": 16,
                "height": 32,
                "labelTop": 6
            },
            {
                "tag": "android dark",
                "platform": Theme.Android,
                "dark": true,
                "fill": "#e6ffffff",
                "text": "#ff000000",
                "fontSize": 14,
                "line": 20,
                "padding": 16,
                "height": 32,
                "labelTop": 6
            },
            {
                "tag": "windows light",
                "platform": Theme.Windows,
                "dark": false,
                "fill": "#e6616161",
                "text": "#ffffffff",
                "fontSize": 12,
                "line": 17,
                "padding": 8,
                "height": 25,
                "labelTop": 4
            }
        ];
    }

    function test_look(data: var) {
        const stage = createStage();
        stage.Theme.platform = data.platform;
        stage.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        const tooltip = createTarget(stage, 180, 50).tooltip;
        showNow(tooltip);
        const fill = tooltip.background as Rectangle;
        verify(fill);
        compareColor(fill.color, data.fill, "fill");
        compare(fill.radius, 4);
        const label = tooltip.labelItem as Text;
        verify(label);
        compareColor(label.color, data.text, "text");
        compare(label.font.pixelSize, data.fontSize);
        compare(label.font.weight, Font.Normal);
        compare(label.lineHeight, data.line);
        compare(label.height, data.line);
        compare(label.lineCount, 1);
        const outer = box(fill);
        const line = box(label);
        compare(outer.height, data.height);
        fuzzyCompare(outer.width, label.implicitWidth + 2 * data.padding, 0.001, "width");
        fuzzyCompare(line.x - outer.x, data.padding, 0.001, "label x");
        fuzzyCompare(line.y - outer.y, data.labelTop, 0.001, "label y");
    }

    // The message is drawn with the scaler of the MediaQuery, as any Text (flutter 3.47.9:
    // widgets/text.dart:750), without a clamp: its size of the platform (tooltip.dart:510-515)
    // is scaled through copyWith; the minimum height is not (tooltip.dart:492-497)
    function test_textScale_data(): list<var> {
        return [
            {
                "tag": "ios 2",
                "platform": Theme.IOS,
                "scale": 2,
                "fontSize": 28,
                "line": 40,
                "height": 48
            },
            {
                "tag": "macos 2",
                "platform": Theme.MacOS,
                "scale": 2,
                "fontSize": 24,
                "line": 34,
                "height": 42
            },
            {
                "tag": "ios 1",
                "platform": Theme.IOS,
                "scale": 1,
                "fontSize": 14,
                "line": 20,
                "height": 32
            },
            {
                // 12 * 1.3 = 15.6: a font of 16 and the line of 15.6, round(22.31) = 22
                // (painting/text_style.dart:1419-1420), not the 23 of 16 * 1.43
                "tag": "macos 1.3",
                "platform": Theme.MacOS,
                "scale": 1.3,
                "fontSize": 16,
                "line": 22,
                "height": 30
            },
            {
                "tag": "macos 0.5",
                "platform": Theme.MacOS,
                "scale": 0.5,
                "fontSize": 6,
                "line": 9,
                "height": 24
            }
        ];
    }

    function test_textScale(data: var) {
        const stage = createStage();
        stage.Theme.platform = data.platform;
        stage.Theme.textScale = data.scale;
        const tooltip = createTarget(stage, 180, 50).tooltip;
        showNow(tooltip);
        const label = tooltip.labelItem as Text;
        compare(label.font.pixelSize, data.fontSize);
        compare(label.lineHeight, data.line);
        compare(box(tooltip.background).height, data.height);
    }

    // positionDependentBox around the center of the target, 24 below or above it, 10 from
    // the window's edges
    function test_position_data(): list<var> {
        return [
            {
                "tag": "below",
                "x": 180,
                "y": 50,
                "below": true
            },
            {
                "tag": "above at the bottom",
                "x": 180,
                "y": 220,
                "below": false
            },
            {
                "tag": "left edge",
                "x": 20,
                "y": 50,
                "below": true
            },
            {
                "tag": "right edge",
                "x": 340,
                "y": 50,
                "below": true
            }
        ];
    }

    function test_position(data: var) {
        const tooltip = createTarget(createStage(), data.x, data.y).tooltip;
        showNow(tooltip);
        const outer = box(tooltip.background);
        if (data.below)
            fuzzyCompare(outer.y, data.y + 24, 0.001, "top");
        else
            fuzzyCompare(outer.y + outer.height, data.y - 24, 0.001, "bottom");
        const left = Math.min(Math.max(data.x - outer.width / 2, 10), 360 - outer.width - 10);
        fuzzyCompare(outer.x, left, 0.001, "left");
    }

    // The source preferring above where both fit
    function test_preferAbove() {
        const tooltip = createTarget(createStage(), 180, 120).tooltip;
        tooltip.preferBelow = false;
        showNow(tooltip);
        const outer = box(tooltip.background);
        fuzzyCompare(outer.y + outer.height, 120 - 24, 0.001, "bottom");
        tooltip.close();
        tryCompare(tooltip, "visible", false);
        tooltip.verticalOffset = 30;
        showNow(tooltip);
        fuzzyCompare(box(tooltip.background).y + outer.height, 120 - 30, 0.001, "bottom");
    }

    // A long message wraps and the tooltip is as wide as the window, with its lines from
    // the start (TextAlign.start, tooltip.dart:435; the overlay's width loosened,
    // raw_tooltip.dart:914): it is centered in the window, as nothing is left beside it
    function test_longMessage() {
        const tooltip = createTarget(createStage(), 40, 50).tooltip;
        tooltip.message = "A tooltip with a long message wraps into several lines when it does not fit into the width of its window, and its box grows in height with the lines of the message, up to two hundred characters in all";
        compare(tooltip.message.length, 200);
        showNow(tooltip);
        const outer = box(tooltip.background);
        const label = tooltip.labelItem as Text;
        compare(outer.x, 0);
        compare(outer.width, 360);
        compare(label.width, 360 - 2 * 8);
        verify(label.lineCount > 2, "lines: " + label.lineCount);
        compare(outer.height, label.lineCount * 17 + 8);
    }

    // The mouse shows it at once and hides it 100 ms after it left, then fades out
    function test_hover() {
        const target = createTarget(createStage(), 180, 50);
        const tooltip = target.tooltip;
        mouseMove(target, 20, 20);
        verify(tooltip.visible, "shown at once (waitDuration 0)");
        tryCompare(tooltip, "opened", true);
        mouseMove(target, 30, 20);
        verify(tooltip.visible);
        mouseMove(testCase, 300, 200);
        wait(50);
        verify(tooltip.opened, "still shown within the exit duration");
        tryCompare(tooltip, "visible", false);
    }

    // waitDuration delays the show of the mouse
    function test_waitDuration() {
        const target = createTarget(createStage(), 180, 50);
        const tooltip = target.tooltip;
        tooltip.waitDuration = 300;
        mouseMove(target, 20, 20);
        wait(100);
        verify(!tooltip.visible);
        tryCompare(tooltip, "visible", true);
        // leaving before the wait is over shows nothing
        mouseMove(testCase, 300, 200);
        tryCompare(tooltip, "visible", false);
        mouseMove(target, 20, 20);
        wait(50);
        mouseMove(testCase, 300, 200);
        wait(400);
        verify(!tooltip.visible);
    }

    // A press anywhere hides it, also one on the target and one by a mouse that still
    // hovers it, and the tooltip comes back only when the mouse enters again
    // (raw_tooltip.dart:665-694)
    function test_pressHides() {
        const stage = createStage();
        const target = createTarget(stage, 180, 50);
        const tooltip = target.tooltip;
        mouseMove(target, 20, 20);
        tryCompare(tooltip, "opened", true);
        mousePress(target, 20, 20);
        testCase.skipIfActivationLost();
        tryCompare(tooltip, "visible", false);
        mouseRelease(target, 20, 20);
        mouseMove(target, 22, 20);
        wait(50);
        verify(!tooltip.visible, "the mouse that pressed does not show it again");
        mouseMove(testCase, 300, 200);
        mouseMove(target, 20, 20);
        tryCompare(tooltip, "opened", true);
        // elsewhere
        mousePress(stage, 300, 200);
        testCase.skipIfActivationLost();
        mouseRelease(stage, 300, 200);
        tryCompare(tooltip, "visible", false);
    }

    function test_enableTapToDismiss() {
        const stage = createStage();
        const tooltip = createTarget(stage, 180, 50).tooltip;
        tooltip.enableTapToDismiss = false;
        showNow(tooltip);
        mouseClick(stage, 300, 200);
        testCase.skipIfActivationLost();
        wait(150);
        verify(tooltip.opened);
    }

    // The tooltip takes no pointer: what lies below it gets the press
    function test_pointerPassesThrough() {
        const stage = createStage();
        const tooltip = createTarget(stage, 180, 50).tooltip;
        showNow(tooltip);
        const outer = box(tooltip.background);
        const before = stage.presses;
        mouseClick(stage, outer.x + outer.width / 2, outer.y + outer.height / 2);
        testCase.skipIfActivationLost();
        compare(stage.presses, before + 1);
    }

    // Moving the mouse to another target hides the first tooltip at once and shows the
    // second without its wait (raw_tooltip.dart:738-759)
    function test_oneAtATime() {
        const stage = createStage();
        const first = createTarget(stage, 100, 50);
        const second = createTarget(stage, 260, 50);
        second.tooltip.waitDuration = 500;
        mouseMove(first, 20, 20);
        tryCompare(first.tooltip, "opened", true);
        mouseMove(second, 20, 20);
        verify(second.tooltip.visible, "shown without the wait");
        tryCompare(first.tooltip, "visible", false);
        // a tooltip shown by the app is dismissed the same way
        first.tooltip.open();
        tryCompare(first.tooltip, "opened", true);
        mouseMove(testCase, 300, 200);
        mouseMove(second, 20, 20);
        tryCompare(first.tooltip, "visible", false);
    }

    // Escape hides every tooltip that is shown, when nothing with the focus takes it
    function test_escape() {
        const stage = createStage();
        const first = createTarget(stage, 100, 50);
        const second = createTarget(stage, 260, 50);
        showNow(first.tooltip);
        showNow(second.tooltip);
        keyClick(Qt.Key_Escape);
        tryCompare(first.tooltip, "visible", false);
        tryCompare(second.tooltip, "visible", false);
    }

    // An item with the focus that takes Escape keeps it, and the tooltip stays
    function test_escapeTakenByTheFocus() {
        const stage = createStage();
        const tooltip = createTarget(stage, 100, 50).tooltip;
        const taker = createTemporaryObject(escapeTakerComponent, stage) as EscapeTaker;
        taker.forceActiveFocus();
        verify(taker.activeFocus);
        showNow(tooltip);
        keyClick(Qt.Key_Escape);
        wait(150);
        verify(tooltip.opened);
        compare(taker.escapes, 1);
    }

    // A tooltip without a message shows nothing (tooltip.dart:545-547)
    function test_emptyMessage() {
        const target = createTarget(createStage(), 180, 50);
        target.tooltip.message = "";
        mouseMove(target, 20, 20);
        wait(50);
        verify(!target.tooltip.visible);
        compare(target.Accessible.description, "");
    }

    // The message is the target's description for assistive technology unless
    // excludeFromSemantics (tooltip.dart:601-604, 620; raw_tooltip.dart:866-873)
    function test_accessibleDescription() {
        const target = createTarget(createStage(), 180, 50);
        compare(target.Accessible.description, "Settings");
        target.tooltip.message = "Bookmark";
        compare(target.Accessible.description, "Bookmark");
        target.tooltip.excludeFromSemantics = true;
        compare(target.Accessible.description, "");
        target.tooltip.excludeFromSemantics = false;
        compare(target.Accessible.description, "Bookmark");
    }

    // A long press of a finger shows it after 500 ms and does not click the button it is
    // on; it stays 1500 ms after the finger is lifted (raw_tooltip.dart:643-650, 712-727)
    function test_longPress() {
        const stage = createStage();
        const button = createTemporaryObject(buttonComponent, stage, {
            "x": 140,
            "y": 30
        }) as TooltipButton;
        const tooltip = button.tooltip;
        clickSpy.target = button;
        clickSpy.clear();
        triggeredSpy.target = tooltip;
        triggeredSpy.clear();
        const touch = touchEvent(button);
        touch.press(0, button, button.width / 2, button.height / 2).commit();
        testCase.skipIfActivationLost();
        wait(300);
        verify(!tooltip.visible, "not before the long press");
        verify(button.down);
        tryCompare(tooltip, "visible", true, 1000);
        compare(triggeredSpy.count, 1);
        tryCompare(tooltip, "opened", true);
        touch.move(0, button, button.width / 2 + 1, button.height / 2).commit();
        verify(tooltip.opened, "a move after the long press keeps it");
        touch.release(0, button, button.width / 2 + 1, button.height / 2).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 0, "the long press did not click");
        verify(!button.down, "the long press canceled the press of the button");
        wait(1000);
        verify(tooltip.opened, "stays after the release");
        tryCompare(tooltip, "visible", false, 2000);
    }

    // The long press without a move before the release
    function test_longPressStillFinger() {
        const stage = createStage();
        const button = createTemporaryObject(buttonComponent, stage, {
            "x": 140,
            "y": 30
        }) as TooltipButton;
        clickSpy.target = button;
        clickSpy.clear();
        const touch = touchEvent(button);
        touch.press(0, button, button.width / 2, button.height / 2).commit();
        testCase.skipIfActivationLost();
        tryCompare(button.tooltip, "visible", true, 1000);
        touch.release(0, button, button.width / 2, button.height / 2).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 0, "the long press did not click");
        verify(!button.down);
    }

    // A short tap clicks the button and shows nothing; a finger that moves more than the
    // touch slop of 18 shows nothing either (flutter 3.47.9: gestures/recognizer.dart:
    // 721-737, gestures/constants.dart:65)
    function test_tapAndSlop() {
        const stage = createStage();
        const button = createTemporaryObject(buttonComponent, stage, {
            "x": 140,
            "y": 30
        }) as TooltipButton;
        clickSpy.target = button;
        clickSpy.clear();
        const touch = touchEvent(button);
        touch.press(0, button, 10, 10).commit();
        touch.release(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
        wait(600);
        verify(!button.tooltip.visible);
        touch.press(0, stage, 150, 40).commit();
        touch.move(0, stage, 150, 59).commit();
        wait(700);
        verify(!button.tooltip.visible, "moved beyond the slop");
        touch.release(0, stage, 150, 59).commit();
    }

    // The mouse never long-presses: a held mouse button hides the tooltip of the hover
    function test_mouseHeldDoesNotShow() {
        const stage = createStage();
        const target = createTarget(stage, 180, 50);
        mouseMove(stage, 300, 200);
        mousePress(stage, 180, 50);
        testCase.skipIfActivationLost();
        wait(700);
        verify(!target.tooltip.visible);
        mouseRelease(stage, 180, 50);
    }

    // triggerMode tap: a tap of a finger shows it for showDuration, on a target that does
    // not take the tap itself (raw_tooltip.dart:651-659, 696-708)
    function test_tapMode() {
        const stage = createStage();
        const target = createTarget(stage, 180, 50);
        const tooltip = target.tooltip;
        tooltip.triggerMode = Tooltip.Tap;
        triggeredSpy.target = tooltip;
        triggeredSpy.clear();
        const touch = touchEvent(target);
        touch.press(0, target, 20, 20).commit();
        touch.release(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        verify(tooltip.visible);
        compare(triggeredSpy.count, 1);
        wait(1000);
        verify(tooltip.opened);
        tryCompare(tooltip, "visible", false, 2000);
    }

    // triggerMode tap on a button: the button takes the tap, as it wins the source's
    // gesture arena, and the tooltip is not shown
    function test_tapModeOnAButton() {
        const stage = createStage();
        const button = createTemporaryObject(buttonComponent, stage, {
            "x": 140,
            "y": 30
        }) as TooltipButton;
        button.tooltip.triggerMode = Tooltip.Tap;
        clickSpy.target = button;
        clickSpy.clear();
        const touch = touchEvent(button);
        touch.press(0, button, 10, 10).commit();
        touch.release(0, button, 10, 10).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
        wait(100);
        verify(!button.tooltip.visible);
    }

    // triggerMode manual: no finger shows it, the mouse still does (raw_tooltip.dart:
    // 349-356)
    function test_manualMode() {
        const stage = createStage();
        const target = createTarget(stage, 180, 50);
        const tooltip = target.tooltip;
        tooltip.triggerMode = Tooltip.Manual;
        const touch = touchEvent(target);
        touch.press(0, target, 20, 20).commit();
        wait(700);
        verify(!tooltip.visible);
        touch.release(0, target, 20, 20).commit();
        testCase.skipIfActivationLost();
        mouseMove(target, 20, 20);
        tryCompare(tooltip, "opened", true);
    }

    // Over a disabled target the mouse and a finger show it as over an enabled one: the
    // source's mouse region and listener are around the child, whatever the child does
    // with the pointer (raw_tooltip.dart:876-883)
    function test_disabledTarget_data(): list<var> {
        return [
            {
                "tag": "itself",
                "holder": false
            },
            {
                "tag": "by its parent",
                "holder": true
            }
        ];
    }

    function createDisabledButton(stage: Item, byItsParent: bool): TooltipButton {
        const holder = createTemporaryObject(holderComponent, stage) as Item;
        const button = createTemporaryObject(buttonComponent, holder, {
            "x": 140,
            "y": 30
        }) as TooltipButton;
        if (byItsParent)
            holder.enabled = false;
        else
            button.enabled = false;
        verify(!button.enabled);
        return button;
    }

    function test_disabledTarget(data: var) {
        const stage = createStage();
        const button = createDisabledButton(stage, data.holder);
        const tooltip = button.tooltip;
        mouseMove(stage, 300, 200);
        mouseMove(stage, 150, 40);
        tryCompare(tooltip, "opened", true);
        mouseMove(stage, 300, 200);
        tryCompare(tooltip, "visible", false);

        triggeredSpy.target = tooltip;
        triggeredSpy.clear();
        const touch = touchEvent(stage);
        touch.press(0, stage, 150, 40).commit();
        testCase.skipIfActivationLost();
        wait(300);
        verify(!tooltip.visible, "not before the long press");
        tryCompare(tooltip, "opened", true, 1000);
        compare(triggeredSpy.count, 1);
        touch.release(0, stage, 150, 40).commit();
        wait(1000);
        verify(tooltip.opened, "stays after the release");
        tryCompare(tooltip, "visible", false, 2000);

        tooltip.triggerMode = Tooltip.Tap;
        touch.press(0, stage, 150, 40).commit();
        touch.release(0, stage, 150, 40).commit();
        tryCompare(tooltip, "opened", true);
        compare(triggeredSpy.count, 2);
    }

    // A finger beside a disabled target is none on it, also when it moves there
    function test_touchBesideADisabledTarget() {
        const stage = createStage();
        const tooltip = createDisabledButton(stage, false).tooltip;
        const touch = touchEvent(stage);
        touch.press(0, stage, 300, 200).commit();
        testCase.skipIfActivationLost();
        wait(700);
        verify(!tooltip.visible);
        touch.move(0, stage, 150, 40).commit();
        wait(700);
        verify(!tooltip.visible);
        touch.release(0, stage, 150, 40).commit();
        wait(50);
        verify(!tooltip.visible);
        tooltip.triggerMode = Tooltip.Tap;
        touch.press(0, stage, 300, 200).commit();
        touch.release(0, stage, 300, 200).commit();
        wait(50);
        verify(!tooltip.visible);
    }

    // A drag that begins on the target scrolls the list it is in and shows no tooltip
    function test_dragScrollsTheList_data(): list<var> {
        return [
            {
                "tag": "enabled",
                "enabled": true
            },
            {
                "tag": "disabled",
                "enabled": false
            }
        ];
    }

    function test_dragScrollsTheList(data: var) {
        const list = createTemporaryObject(listComponent, createStage()) as Flickable;
        const target = createTarget(list.contentItem, 100, 110);
        target.enabled = data.enabled;
        const touch = touchEvent(list);
        touch.press(0, list, 100, 110).commit();
        testCase.skipIfActivationLost();
        for (let y = 100; y >= 30; y -= 10) {
            wait(20);
            touch.move(0, list, 100, y).commit();
        }
        // the list may follow a picture later; the finger is still down, so it goes on by no flick
        tryVerify(() => list.contentY > 20, 1000, "contentY " + list.contentY);
        wait(600);
        verify(!target.tooltip.visible);
        touch.release(0, list, 100, 30).commit();
        verify(!target.tooltip.visible);
    }

    // A button that its click disables keeps its tooltip while the mouse is on it
    function test_targetIsDisabledWhileHovered() {
        const stage = createStage();
        const target = createTarget(stage, 180, 50);
        mouseMove(target, 20, 20);
        tryCompare(target.tooltip, "opened", true);
        target.enabled = false;
        wait(300);
        verify(target.tooltip.opened);
        target.enabled = true;
        wait(300);
        verify(target.tooltip.opened);
        mouseMove(stage, 300, 200);
        tryCompare(target.tooltip, "visible", false);
    }

    // Without a target no mouse is on it
    function test_targetGoesWhileHovered() {
        const target = createTarget(createStage(), 180, 50);
        mouseMove(target, 20, 20);
        tryCompare(target.tooltip, "opened", true);
        target.tooltip.target = null;
        tryCompare(target.tooltip, "visible", false, 1000);
    }

    // A touch elsewhere hides a tooltip that a long press showed
    function test_touchElsewhereHides() {
        const stage = createStage();
        const tooltip = createTarget(stage, 180, 50).tooltip;
        showNow(tooltip);
        const touch = touchEvent(stage);
        touch.press(0, stage, 300, 200).commit();
        touch.release(0, stage, 300, 200).commit();
        testCase.skipIfActivationLost();
        tryCompare(tooltip, "visible", false);
    }

    // The tooltip takes the theme of the item it is declared in (docs/decisions/0017)
    function test_themeOfTheParent() {
        const stage = createStage();
        const holder = createTemporaryObject(holderComponent, stage) as Item;
        holder.Theme.brightness = Theme.Dark;
        const target = createTarget(holder, 180, 50);
        showNow(target.tooltip);
        compareColor((target.tooltip.background as Rectangle).color, "#e6ffffff", "fill");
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
        id: holderComponent

        Item {
            width: 360
            height: 240
        }
    }

    Component {
        id: listComponent

        Flickable {
            width: 360
            height: 240
            contentHeight: 1000
        }
    }

    Component {
        id: buttonComponent

        TooltipButton {}
    }

    Component {
        id: escapeTakerComponent

        EscapeTaker {}
    }

    SignalSpy {
        id: clickSpy

        signalName: "clicked"
    }

    SignalSpy {
        id: triggeredSpy

        signalName: "triggered"
    }
}
