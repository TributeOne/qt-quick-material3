// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Shapes
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's CheckBox: its size by platform, the box, its side and the check mark in
// every state, the reaction of a hover, the focus and a press, the order of the values,
// the keys, and what it says to assistive technology, with the numbers of the source
// (checkbox.dart, generated/checkbox_defaults_m3.g.dart, flutter 3.47.9:
// widgets/toggleable.dart). The animations at moments are in tst_checkboxmotion.cpp; here
// a change is waited for until it has settled.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile: a disturbance of the test, not a wrong result (as in
    // tst_switchlisttile.qml). Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createStage(platform: int): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = Theme.Light;
        // the synthetic pointer away from the control
        mouseMove(stage, 140, 110);
        return stage;
    }

    function indicatorOf(control: CheckBox): CheckBoxIndicator {
        const indicator = control.indicator as CheckBoxIndicator;
        verify(indicator);
        return indicator;
    }

    // Waits until the toggle animation has come to rest at the value
    function settle(indicator: CheckBoxIndicator, position: real) {
        tryCompare(indicator, "position", position);
    }

    // The Tab key goes to the item: pressed where the system lets it reach every control,
    // and given as the key would give it where the system keeps it to text fields and
    // lists (a setting of macOS)
    function tabTo(item: Item) {
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            keyClick(Qt.Key_Tab);
        else
            item.forceActiveFocus(Qt.TabFocusReason);
    }

    // Color.withOpacity, which keeps 8 bits of the opacity (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:345-348)
    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
    }

    // a over b, b opaque
    function over(a: color, b: color): color {
        return Qt.rgba(a.r * a.a + b.r * (1 - a.a), a.g * a.a + b.g * (1 - a.a), a.b * a.a + b.b * (1 - a.a), 1);
    }

    function same(a: color, b: color): bool {
        return Math.abs(a.r - b.r) < 0.01 && Math.abs(a.g - b.g) < 0.01 && Math.abs(a.b - b.b) < 0.01 && Math.abs(a.a - b.a) < 0.01;
    }

    function sameRgb(a: color, b: color): bool {
        return Math.abs(a.r - b.r) < 0.02 && Math.abs(a.g - b.g) < 0.02 && Math.abs(a.b - b.b) < 0.02;
    }

    // Waits until the reaction has the color, after the fades of 50 ms. The arrow function
    // only hands its values on (CONTRIBUTING.md, the traps of qmllint).
    function waitForReactionColor(indicator: CheckBoxIndicator, expected: color) {
        tryVerify(() => testCase.same(indicator.reactionColor, expected), 1000);
        verify(testCase.same((indicator.reactionItem as Rectangle).color, expected));
    }

    function comparePoints(actual: list<point>, expected: list<point>, what: string) {
        compare(actual.length, expected.length, what + " count");
        for (let i = 0; i < expected.length; ++i) {
            fuzzyCompare(actual[i].x, expected[i].x, 0.0001, what + " x" + i);
            fuzzyCompare(actual[i].y, expected[i].y, 0.0001, what + " y" + i);
        }
    }

    // The box: kMinInteractiveDimension 48 where the tap target size is padded (ios,
    // android), 8 less where it is shrinkWrap (the desktop) (checkbox.dart:549-559,
    // generated/checkbox_defaults_m3.g.dart:127, 130; theme_data.dart:481-489); the box of
    // 18 in its middle (checkbox.dart:438, 873)
    function test_size_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                size: 48
            },
            {
                tag: "android",
                platform: Theme.Android,
                size: 48
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                size: 40
            },
            {
                tag: "linux",
                platform: Theme.Linux,
                size: 40
            }
        ];
    }

    function test_size(data: var) {
        const stage = createStage(data.platform);
        const control = stage.control;
        compare(control.implicitWidth, data.size);
        compare(control.implicitHeight, data.size);
        compare(control.width, data.size);
        compare(control.height, data.size);
        const indicator = indicatorOf(control);
        compare(indicator.x, 0);
        compare(indicator.y, 0);
        compare(indicator.width, data.size);
        compare(indicator.height, data.size);
        const box = indicator.boxItem as Rectangle;
        compare(box.x, (data.size - 18) / 2);
        compare(box.y, (data.size - 18) / 2);
        compare(box.width, 18);
        compare(box.height, 18);
        // RoundedRectangleBorder with the radius 2 (generated/checkbox_defaults_m3.g.dart:133-134)
        compare(box.radius, 2);
    }

    // Unchecked and checked, enabled: the fill transparent and primary
    // (generated/checkbox_defaults_m3.g.dart:59, 61), the side 2 in onSurfaceVariant and
    // none when selected (:42, 28), the check mark onPrimary (:78)
    function test_uncheckedAndChecked() {
        const stage = createStage(Theme.MacOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const indicator = indicatorOf(control);
        const box = indicator.boxItem as Rectangle;
        const side = indicator.sideItem as Rectangle;

        verify(!control.checked);
        compare(indicator.position, 0);
        compare(box.color.a, 0);
        verify(side.visible);
        compare(side.parent, box);
        compare(side.width, 18);
        compare(side.radius, 2);
        compare(side.border.width, 2);
        compare(side.border.color, scheme.onSurfaceVariant);
        compare(side.color.a, 0);
        verify(!indicator.checkItem.visible);
        compare(indicator.markPoints.length, 0);
        verify(!indicator.reactionItem.visible);

        control.checked = true;
        settle(indicator, 1);
        compare(box.color, scheme.primary);
        verify(!side.visible);
        verify(indicator.checkItem.visible);
        compare(indicator.checkColor, scheme.onPrimary);
        compare(box.width, 18);
        compare(box.x, 11);
        verify(!indicator.reactionItem.visible);

        control.checked = false;
        settle(indicator, 0);
        compare(box.color.a, 0);
        verify(side.visible);
        compare(side.border.width, 2);
        compare(side.border.color, scheme.onSurfaceVariant);
        verify(!indicator.checkItem.visible);
    }

    // The check mark: the points 0.15/0.45, 0.4/0.7, 0.85/0.25 of the box of 18
    // (checkbox.dart:830-832), a stroke of 2 (:827, 687)
    function test_checkMark() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        const indicator = indicatorOf(control);
        control.checked = true;
        settle(indicator, 1);
        // the box at 15, 15 in the 48 square
        comparePoints(indicator.markPoints, [Qt.point(15 + 2.7, 15 + 8.1), Qt.point(15 + 7.2, 15 + 12.6), Qt.point(15 + 15.3, 15 + 4.5)], "check");
        compare(indicator.strokeWidth, 2);
        verify(!indicator.markIsDash);
    }

    // What is drawn of the mark is the outline of its stroke of 2 with butt caps and a miter
    // join, filled (checkbox.dart:779-784): the check at rest with the tip of its join
    // below the corner and the notch above it, the dash a rectangle; the same shape as the
    // stroke itself, whose ends Qt would not smooth
    function test_markOutline() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        const indicator = indicatorOf(control);
        compare(indicator.markOutline.length, 0);
        control.checked = true;
        settle(indicator, 1);
        const r = Math.SQRT1_2;
        const a = Qt.point(15 + 2.7, 15 + 8.1);
        const b = Qt.point(15 + 7.2, 15 + 12.6);
        const c = Qt.point(15 + 15.3, 15 + 4.5);
        comparePoints(indicator.markOutline, [Qt.point(a.x - r, a.y + r), Qt.point(b.x, b.y + 2 * r), Qt.point(c.x + r, c.y + r), Qt.point(c.x - r, c.y - r), Qt.point(b.x, b.y - 2 * r), Qt.point(a.x + r, a.y - r), Qt.point(a.x - r, a.y + r)], "check");
        const shape = indicator.checkItem as Shape;
        const path = shape.data[0] as ShapePath;
        verify(path);
        compare(path.fillColor, indicator.checkColor);
        verify(path.strokeWidth < 0);
        compare(shape.preferredRendererType, Shape.CurveRenderer);

        // the first stroke alone: a rectangle
        const half = Qt.point((a.x + b.x) / 2, (a.y + b.y) / 2);
        comparePoints(CheckMarkOutline.of([a, half], 1), [Qt.point(a.x - r, a.y + r), Qt.point(half.x - r, half.y + r), Qt.point(half.x + r, half.y - r), Qt.point(a.x + r, a.y - r), Qt.point(a.x - r, a.y + r)], "first stroke");
        // a second stroke without a length adds nothing to it
        comparePoints(CheckMarkOutline.of([a, b, b], 1), CheckMarkOutline.of([a, b], 1), "corner");
        // a second stroke shorter than the half width: the join, and its end from the outer
        // side to its end point, which lies on the end of the first stroke
        const near = Qt.point(b.x + 0.5 * r, b.y - 0.5 * r);
        comparePoints(CheckMarkOutline.of([a, b, near], 1), [Qt.point(a.x - r, a.y + r), Qt.point(b.x, b.y + 2 * r), Qt.point(near.x + r, near.y + r), near, Qt.point(b.x + r, b.y - r), Qt.point(a.x + r, a.y - r), Qt.point(a.x - r, a.y + r)], "short second stroke");
        // nothing of no line and of a line without a length
        compare(CheckMarkOutline.of([], 1).length, 0);
        compare(CheckMarkOutline.of([a, a], 1).length, 0);

        control.tristate = true;
        control.checkState = Qt.PartiallyChecked;
        settle(indicator, 1);
        comparePoints(indicator.markOutline, [Qt.point(15 + 3.6, 25), Qt.point(15 + 14.4, 25), Qt.point(15 + 14.4, 23), Qt.point(15 + 3.6, 23), Qt.point(15 + 3.6, 25)], "dash");
    }

    // The dash of a tristate check box that is partially checked: from 0.2 to 0.8 at the
    // half height (checkbox.dart:859-861), the fill and its color as when checked
    function test_dash() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const indicator = indicatorOf(control);
        control.tristate = true;
        control.checkState = Qt.PartiallyChecked;
        settle(indicator, 1);
        verify(indicator.markIsDash);
        comparePoints(indicator.markPoints, [Qt.point(15 + 3.6, 24), Qt.point(15 + 14.4, 24)], "dash");
        compare((indicator.boxItem as Rectangle).color, scheme.primary);
        compare(indicator.checkColor, scheme.onPrimary);
        verify(indicator.checkItem.visible);
        // to checked: the dash shrinks away, then the check mark is drawn
        // (checkbox.dart:897-918)
        control.checkState = Qt.Checked;
        settle(indicator, 1);
        verify(!indicator.markIsDash);
        compare(indicator.markPoints.length, 3);
    }

    // Disabled: the fill onSurface at 0.38 when selected, transparent when not
    // (generated/checkbox_defaults_m3.g.dart:51, 53), the side onSurface at 0.38 and a
    // transparent one when selected (:25, 23), the check mark the surface (:70); in both
    // themes, with no opacity of its own
    function test_disabled_data(): var {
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

    function test_disabled(data: var) {
        const stage = createStage(Theme.MacOS);
        stage.Theme.brightness = data.brightness;
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const indicator = indicatorOf(control);
        const box = indicator.boxItem as Rectangle;
        const side = indicator.sideItem as Rectangle;
        control.enabled = false;
        verify(!indicator.enabled);
        compare(control.opacity, 1);
        compare(indicator.opacity, 1);
        compare(box.color.a, 0);
        verify(side.visible);
        compare(side.border.width, 2);
        verify(same(side.border.color, withOpacity(scheme.onSurface, 0.38)), "side, unchecked");

        control.checked = true;
        settle(indicator, 1);
        verify(same(box.color, withOpacity(scheme.onSurface, 0.38)), "fill, checked");
        verify(!side.visible);
        compare(indicator.checkColor, scheme.surface);
        verify(indicator.checkItem.visible);
    }

    // isError: the side error (generated/checkbox_defaults_m3.g.dart:31), the fill error
    // (:57) and the check mark onError (:76)
    function test_error() {
        const stage = createStage(Theme.MacOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        const indicator = indicatorOf(control);
        const box = indicator.boxItem as Rectangle;
        const side = indicator.sideItem as Rectangle;
        control.isError = true;
        verify(indicator.isError);
        compare(side.border.color, scheme.error);
        compare(side.border.width, 2);
        control.checked = true;
        settle(indicator, 1);
        compare(box.color, scheme.error);
        compare(indicator.checkColor, scheme.onError);
        // a disabled check box has the disabled colors, error or not (:21-26, 49-54, 68-73)
        control.enabled = false;
        verify(same(box.color, withOpacity(scheme.onSurface, 0.38)), "fill, disabled");
        compare(indicator.checkColor, scheme.surface);
    }

    // The side of a hovered or focused check box that is not checked is onSurface
    // (generated/checkbox_defaults_m3.g.dart:36-40); the states of a check box hold no
    // pressed (flutter 3.47.9: widgets/toggleable.dart:297-302)
    function test_sideOfStates() {
        const stage = createStage(Theme.MacOS);
        const scheme = stage.Theme.colorScheme;
        const indicator = indicatorOf(stage.control);
        const side = indicator.sideItem as Rectangle;
        indicator.pressed = true;
        compare(side.border.color, scheme.onSurfaceVariant);
        indicator.pressed = false;
        indicator.hovered = true;
        compare(side.border.color, scheme.onSurface);
        indicator.hovered = false;
        indicator.focused = true;
        compare(side.border.color, scheme.onSurface);
    }

    // The reaction: a circle around the middle of the box, below it; with the splash radius
    // 20 (generated/checkbox_defaults_m3.g.dart:124) at once while hovered or focused
    // (flutter 3.47.9: widgets/toggleable.dart:640-642), in the overlay color of the state
    // (generated/checkbox_defaults_m3.g.dart:98-119) once the fade of 50 ms is over
    function test_reaction_data(): var {
        return [
            {
                tag: "hovered",
                checked: false,
                hovered: true,
                focused: false,
                role: "onSurface",
                opacity: 0.08
            },
            {
                tag: "hovered, checked",
                checked: true,
                hovered: true,
                focused: false,
                role: "primary",
                opacity: 0.08
            },
            {
                tag: "focused",
                checked: false,
                hovered: false,
                focused: true,
                role: "onSurface",
                opacity: 0.1
            },
            {
                tag: "focused, checked",
                checked: true,
                hovered: false,
                focused: true,
                role: "primary",
                opacity: 0.1
            },
            {
                // the focus's color is resolved with the hover in the states, where the
                // hover comes first (checkbox.dart:596-604, :113-117 of the defaults)
                tag: "hovered and focused",
                checked: false,
                hovered: true,
                focused: true,
                role: "onSurface",
                opacity: 0.08
            }
        ];
    }

    function test_reaction(data: var) {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const indicator = indicatorOf(stage.control);
        stage.control.checked = data.checked;
        settle(indicator, data.checked ? 1 : 0);
        const reaction = indicator.reactionItem as Rectangle;
        verify(!reaction.visible);
        indicator.hovered = data.hovered;
        indicator.focused = data.focused;
        verify(reaction.visible);
        compare(reaction.width, 40);
        compare(reaction.height, 40);
        compare(reaction.radius, 20);
        compare(reaction.x, 4);
        compare(reaction.y, 4);
        // below the box
        verify(reaction.z <= indicator.boxItem.z);
        verify(indicator.children.indexOf(reaction) < indicator.children.indexOf(indicator.boxItem));
        waitForReactionColor(indicator, withOpacity(scheme[data.role], data.opacity));

        indicator.hovered = false;
        indicator.focused = false;
        tryCompare(reaction, "visible", false);
    }

    // A press: the circle grows to the splash radius in 100 ms (flutter 3.47.9:
    // widgets/toggleable.dart:106, 162-163), primary at 0.1 for an unchecked check box and
    // onSurface at 0.1 for a checked one (generated/checkbox_defaults_m3.g.dart:100, 111),
    // and shrinks away after the release
    function test_pressReaction() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const indicator = indicatorOf(stage.control);
        const reaction = indicator.reactionItem as Rectangle;
        indicator.pressed = true;
        tryCompare(reaction, "width", 40);
        verify(same(reaction.color, withOpacity(scheme.primary, 0.1)), "unchecked");
        indicator.pressed = false;
        tryCompare(reaction, "visible", false);

        stage.control.checked = true;
        settle(indicator, 1);
        indicator.pressed = true;
        tryCompare(reaction, "width", 40);
        verify(same(reaction.color, withOpacity(scheme.onSurface, 0.1)), "checked");
        // a hover gives way to the press's color while the press is down
        // (checkbox.dart:630-637)
        indicator.hovered = true;
        waitForReactionColor(indicator, withOpacity(scheme.onSurface, 0.1));
        indicator.pressed = false;
        waitForReactionColor(indicator, withOpacity(scheme.primary, 0.08));
    }

    // A mouse press on the control drives the reaction, a mouse over it the hover
    function test_pointer() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        const indicator = indicatorOf(control);
        mouseMove(control, 20, 20);
        tryCompare(indicator, "hovered", true);
        mousePress(control, 20, 20);
        testCase.skipIfActivationLost();
        verify(indicator.pressed);
        mouseRelease(control, 20, 20);
        verify(!indicator.pressed);
        verify(control.checked);
        mouseMove(stage, 140, 110);
        tryCompare(indicator, "hovered", false);
    }

    // What is drawn, in a window that draws with the graphics card: the stroke of the check
    // mark on the fill, the fill beside it, the side of an unchecked box and the inside of
    // it, on the surface. The software renderer of the platform offscreen draws the shape's
    // stroke differently.
    function pixelAt(control: Item, x: real, y: real): color {
        const image = grabImage(control);
        return Pixels.at(image, control, x, y);
    }

    function test_pixels() {
        const stage = createStage(Theme.MacOS);
        if (stage.GraphicsInfo.api === GraphicsInfo.Software)
            skip("The check mark's pixels need a window that draws with the graphics card");
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        // the box from 11 to 29
        verify(sameRgb(pixelAt(control, 12, 20), scheme.onSurfaceVariant), "side, unchecked");
        verify(sameRgb(pixelAt(control, 20, 20), scheme.surface), "inside, unchecked");
        verify(sameRgb(pixelAt(control, 5, 20), scheme.surface), "beside the box");
        control.checked = true;
        settle(indicatorOf(control), 1);
        // the middle of the first stroke, (2.7, 8.1) to (7.2, 12.6) in the box
        verify(sameRgb(pixelAt(control, 11 + 4.95, 11 + 10.35), scheme.onPrimary), "first stroke");
        // the middle of the second stroke, (7.2, 12.6) to (15.3, 4.5)
        verify(sameRgb(pixelAt(control, 11 + 11.25, 11 + 8.55), scheme.onPrimary), "second stroke");
        verify(sameRgb(pixelAt(control, 11 + 14, 11 + 14), scheme.primary), "fill");
        verify(sameRgb(pixelAt(control, 11 + 3, 11 + 3), scheme.primary), "fill, top left");
    }

    // The fill and the side drawn by the platform offscreen too: Rectangles
    function test_boxPixels() {
        const stage = createStage(Theme.MacOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        verify(sameRgb(pixelAt(control, 11.5, 20), scheme.onSurfaceVariant), "side, unchecked");
        verify(sameRgb(pixelAt(control, 20, 20), scheme.surface), "inside, unchecked");
        control.checked = true;
        settle(indicatorOf(control), 1);
        verify(sameRgb(pixelAt(control, 11 + 15, 11 + 15), scheme.primary), "fill");
        control.enabled = false;
        verify(sameRgb(pixelAt(control, 11 + 15, 11 + 15), over(withOpacity(scheme.onSurface, 0.38), scheme.surface)), "fill, disabled");
    }

    // A tap: false to true, true to false, or to null when tristate, and null to false
    // (flutter 3.47.9: widgets/toggleable.dart:237-250)
    function test_order() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        mouseClick(control);
        compare(control.checkState, Qt.Checked);
        mouseClick(control);
        compare(control.checkState, Qt.Unchecked);
        control.tristate = true;
        mouseClick(control);
        compare(control.checkState, Qt.Checked);
        mouseClick(control);
        compare(control.checkState, Qt.PartiallyChecked);
        mouseClick(control);
        compare(control.checkState, Qt.Unchecked);
    }

    function test_toggles() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        toggledSpy.target = control;
        toggledSpy.clear();

        mouseClick(control);
        testCase.skipIfActivationLost();
        verify(control.checked);
        compare(toggledSpy.count, 1);
        mouseClick(control);
        verify(!control.checked);
        compare(toggledSpy.count, 2);

        verify(control.activeFocusOnTab);
        stage.before.forceActiveFocus();
        testCase.tabTo(control);
        verify(control.activeFocus);
        keyClick(Qt.Key_Space);
        verify(control.checked);
        compare(toggledSpy.count, 3);

        // setting it is no change by the user
        control.checked = false;
        compare(toggledSpy.count, 3);

        control.enabled = false;
        mouseClick(control);
        verify(!control.checked);
        compare(toggledSpy.count, 3);
    }

    // Return and Enter toggle the check box as Space does: the source's ActivateIntent
    // (flutter 3.47.9: widgets/toggleable.dart:117, widgets/app.dart:1265-1267); a
    // disabled check box takes no key
    function test_returnAndEnterToggle() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        toggledSpy.target = control;
        toggledSpy.clear();
        stage.before.forceActiveFocus();
        testCase.tabTo(control);
        verify(control.activeFocus);
        verify(indicatorOf(control).focused);
        keyClick(Qt.Key_Return);
        verify(control.checked);
        compare(toggledSpy.count, 1);
        keyClick(Qt.Key_Enter);
        verify(!control.checked);
        compare(toggledSpy.count, 2);
        control.enabled = false;
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        verify(!control.checked);
        compare(toggledSpy.count, 2);
    }

    // The source's painter is not mirrored: the box and the check mark stay where they are
    function test_mirrored() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(control.mirrored);
        control.checked = true;
        const indicator = indicatorOf(control);
        settle(indicator, 1);
        compare(indicator.boxItem.x, 11);
        comparePoints(indicator.markPoints, [Qt.point(11 + 2.7, 11 + 8.1), Qt.point(11 + 7.2, 11 + 12.6), Qt.point(11 + 15.3, 11 + 4.5)], "check");
    }

    // checked is value ?? false, mixed the null of a tristate check box
    // (checkbox.dart:650-653)
    function test_accessibility() {
        const stage = createStage(Theme.MacOS);
        const control = stage.control;
        control.text = "Remember";
        compare(control.Accessible.name, "Remember");
        verify(control.Accessible.checkable);
        verify(!control.Accessible.checked);
        verify(!control.Accessible.checkStateMixed);
        control.checked = true;
        verify(control.Accessible.checked);
        control.tristate = true;
        control.checkState = Qt.PartiallyChecked;
        verify(!control.Accessible.checked);
        verify(control.Accessible.checkStateMixed);
    }

    name: "CheckBox"
    when: windowShown
    width: 200
    height: 200

    component Stage: FocusScope {
        id: stage

        property alias control: control
        property alias before: before

        width: 150
        height: 120

        Rectangle {
            anchors.fill: parent
            color: stage.Theme.colorScheme.surface
        }

        Item {
            id: before

            activeFocusOnTab: true
        }

        CheckBox {
            id: control
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    SignalSpy {
        id: toggledSpy

        signalName: "toggled"
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
