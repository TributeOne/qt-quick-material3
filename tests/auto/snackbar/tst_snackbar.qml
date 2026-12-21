// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import QtQuick.Templates as T
import Material3

// The SnackBar when it has fully entered: its parts per platform against the measures of
// the reference (tools/golden/reference/snack_bar, in logical pixels of the scene), its
// colors against the reference's pixels and the source's generated defaults, the action
// and the close icon, the action's own line, focus, the keyboard, and what lies beside
// the bar. The moments of the entrance and the exit and the display time are in
// tst_snackbaranimation.cpp, on a clock of the test's own.
//
// The scene is the reference's: the bar in an item of 360 x 160 that stands for the
// Scaffold. The text is set in Roboto, the family of the reference, loaded from
// tools/golden/fonts.
TestCase {
    id: testCase

    name: "SnackBar"
    when: windowShown
    width: 360
    height: 176

    // The Scaffold of the scene, below which Theme is set as an app sets it
    component Stage: Item {
        id: stage

        property int pressesBelow: 0

        width: 360
        height: 160
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light

        MouseArea {
            anchors.fill: parent
            onPressed: ++stage.pressesBelow
        }
    }

    // What QFont makes of the letter spacing 0.1 of labelLarge leaves the width of
    // "Action" a few hundredths below the reference's 41.233 (as in tst_buttons.qml)
    readonly property real textTolerance: 0.1

    // A press in a real window is given up when another application becomes active
    // meanwhile (as in tests/auto/ink/tst_hoversensor.qml): a test that clicks calls
    // skipIfActivationLost() after the click. Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createStage(platform: int, dark: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        return stage;
    }

    function createBar(stage: Item, properties: var): SnackBar {
        const bar = createTemporaryObject(barComponent, stage, properties) as SnackBar;
        verify(bar);
        // A popup takes its Theme from its parent item (docs/decisions/0017): the bar has
        // the stage's
        bar.parent = stage;
        return bar;
    }

    function openBar(bar: SnackBar) {
        bar.open();
        tryCompare(bar, "opened", true);
    }

    // The box of a part in the scene, of which the stage is the top left
    function box(part: Item): rect {
        return part.mapToItem(null, Qt.rect(0, 0, part.width, part.height));
    }

    // The button a part belongs to
    function buttonOf(part: Item): Item {
        let item = part;
        while (item && !(item instanceof IconButton))
            item = item.parent;
        verify(item, "the button of a part");
        return item;
    }

    function compareBox(actual: rect, expected: var, tolerance: real, what: string) {
        fuzzyCompare(actual.x, expected[0], tolerance, what + " x");
        fuzzyCompare(actual.y, expected[1], 0.001, what + " y");
        fuzzyCompare(actual.width, expected[2], tolerance, what + " width");
        fuzzyCompare(actual.height, expected[3], 0.001, what + " height");
    }

    // Whether two colors are the same to the 8 bits per channel of a picture
    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(sameColor(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    function test_robotoIsLoaded() {
        compare(regular.status, FontLoader.Ready);
        compare(medium.status, FontLoader.Ready);
        const bar = createBar(createStage(Theme.MacOS, false), {});
        compare((bar.labelItem as Text).fontInfo.family, "Roboto");
        // contentTextStyle: bodyMedium (snackbar_defaults_m3.g.dart:41-42,
        // typography_defaults_m3.g.dart)
        compare((bar.labelItem as Text).font.pixelSize, 14);
        compare((bar.labelItem as Text).font.weight, Font.Normal);
    }

    // tools/golden/reference/snack_bar/<scene>.enabled.<platform>.<theme>.json: the parts
    // in the scene
    function test_geometry_data(): list<var> {
        return [
            {
                "tag": "text, light",
                "platform": Theme.MacOS,
                "dark": false,
                "properties": {},
                "container": [0, 112, 360, 48],
                "label": [24, 126, 312, 20]
            },
            {
                "tag": "text, dark",
                "platform": Theme.MacOS,
                "dark": true,
                "properties": {},
                "container": [0, 112, 360, 48],
                "label": [24, 126, 312, 20]
            },
            {
                "tag": "action, ios",
                "platform": Theme.IOS,
                "dark": false,
                "properties": {
                    "actionLabel": "Action"
                },
                "container": [0, 112, 360, 48],
                "label": [24, 126, 222.767, 20],
                "action": [258.767, 116, 89.233, 40]
            },
            {
                "tag": "action, macos",
                "platform": Theme.MacOS,
                "dark": false,
                "properties": {
                    "actionLabel": "Action"
                },
                "container": [0, 112, 360, 48],
                "label": [24, 126, 222.767, 20],
                "action": [258.767, 120, 89.233, 32]
            },
            {
                "tag": "close icon, ios",
                "platform": Theme.IOS,
                "dark": false,
                "properties": {
                    "showCloseIcon": true
                },
                "container": [0, 112, 360, 48],
                "label": [24, 126, 284, 20],
                "closeIcon": [322, 124, 24, 24]
            },
            {
                "tag": "close icon, macos",
                "platform": Theme.MacOS,
                "dark": false,
                "properties": {
                    "showCloseIcon": true
                },
                "container": [0, 112, 360, 48],
                "label": [24, 126, 292, 20],
                "closeIcon": [326, 124, 24, 24]
            },
            {
                "tag": "floating",
                "platform": Theme.MacOS,
                "dark": false,
                "properties": {
                    "behavior": SnackBar.Floating
                },
                "container": [15, 102, 330, 48],
                "label": [31, 116, 298, 20]
            }
        ];
    }

    function test_geometry(data: var) {
        const bar = createBar(createStage(data.platform, data.dark), data.properties);
        openBar(bar);
        compareBox(box(bar.background), data.container, 0.001, "container");
        compareBox(box(bar.labelItem), data.label, textTolerance, "label");
        // baseline: 14.795 below the top of the label (the reference's baseline less its
        // top); Qt's font metrics put it within a quarter pixel (as in tst_buttons.qml)
        fuzzyCompare((bar.labelItem as Text).baselineOffset, 14.795, 0.25, "baseline");
        if (data.action !== undefined)
            compareBox(box(bar.actionItem), data.action, textTolerance, "action");
        else
            compare(bar.actionItem, null);
        if (data.closeIcon !== undefined)
            compareBox(box(bar.closeIconItem), data.closeIcon, 0.001, "close icon");
        else
            compare(bar.closeIconItem, null);
    }

    // A part that does not exist is null, and appears and goes with what makes it
    function test_partsNullWhenAbsent() {
        const bar = createBar(createStage(Theme.MacOS, false), {});
        openBar(bar);
        verify(bar.labelItem);
        compare(bar.actionItem, null);
        compare(bar.closeIconItem, null);
        compare(bar.actionButton, null);
        buttonSpy.target = bar;
        bar.actionLabel = "Action";
        verify(bar.actionItem);
        compare(buttonSpy.count, 1);
        compare(bar.actionButton.text, "Action");
        bar.showCloseIcon = true;
        verify(bar.closeIconItem);
        bar.actionLabel = "";
        compare(bar.actionItem, null);
        compare(bar.actionButton, null);
        bar.showCloseIcon = false;
        compare(bar.closeIconItem, null);
    }

    // The bar is as wide as its parent and follows it
    function test_followsTheParent() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {});
        openBar(bar);
        stage.width = 300;
        compareBox(box(bar.background), [0, 112, 300, 48], 0.001, "container");
        compareBox(box(bar.labelItem), [24, 126, 252, 20], 0.001, "label");
        stage.height = 100;
        compareBox(box(bar.background), [0, 52, 300, 48], 0.001, "container");
    }

    // The floating bar keeps the distances of margin
    function test_margin() {
        const bar = createBar(createStage(Theme.MacOS, false), {
            "behavior": SnackBar.Floating
        });
        compare(bar.margin.left, 15);
        compare(bar.margin.top, 5);
        compare(bar.margin.right, 15);
        compare(bar.margin.bottom, 10);
        openBar(bar);
        bar.margin.left = 20;
        bar.margin.bottom = 30;
        compareBox(box(bar.background), [20, 82, 325, 48], 0.001, "container");
        compareBox(box(bar.labelItem), [36, 96, 293, 20], 0.001, "label");
        // and is no part of the fixed bar's box
        bar.behavior = SnackBar.Fixed;
        compareBox(box(bar.background), [0, 112, 360, 48], 0.001, "container");
    }

    // Insets of the safe area, of the bar's parent or of the window
    function setInsets(item: Item, left: real, top: real, right: real, bottom: real) {
        item.SafeArea.additionalMargins.left = left;
        item.SafeArea.additionalMargins.top = top;
        item.SafeArea.additionalMargins.right = right;
        item.SafeArea.additionalMargins.bottom = bottom;
    }

    // The fixed bar's color reaches the edges and its rows are inside the insets
    // (SafeArea(top: false), snack_bar.dart:811-813)
    function test_safeAreaFixed() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {});
        setInsets(stage, 20, 50, 30, 34);
        openBar(bar);
        compareBox(box(bar.background), [0, 160 - 82, 360, 82], 0.001, "container");
        compareBox(box(bar.labelItem), [20 + 24, 78 + 14, 360 - 50 - 48, 20], 0.001, "label");

        bar.showCloseIcon = true;
        // 2 and half of what the button is larger than its icon before the inset
        compareBox(box(bar.closeIconItem), [360 - 30 - 2 - 8 - 24, 78 + 12, 24, 24], 0.001, "close icon");
        const popupItem = bar.background.parent;
        popupItem.LayoutMirroring.enabled = true;
        popupItem.LayoutMirroring.childrenInherit = true;
        compareBox(box(bar.closeIconItem), [20 + 2 + 8, 78 + 12, 24, 24], 0.001, "close icon, mirrored");
    }

    // The floating bar is above the lower inset with its margin (scaffold.dart:1345-1356)
    // and inside the ones at its sides (snack_bar.dart:846)
    function test_safeAreaFloating() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "behavior": SnackBar.Floating
        });
        setInsets(stage, 20, 50, 30, 34);
        openBar(bar);
        compareBox(box(bar.background), [20 + 15, 160 - 34 - 10 - 48, 360 - 50 - 30, 48], 0.001, "container");
        compareBox(box(bar.labelItem), [35 + 16, 68 + 14, 280 - 32, 20], 0.001, "label");
    }

    // The window's inset counts as far as the parent reaches into it: the stage ends 16
    // above the window's lower edge
    function test_safeAreaOfTheWindow() {
        const stage = createStage(Theme.MacOS, false);
        const root = testCase.Window.contentItem;
        const bar = createBar(stage, {});
        compare(root.height, 176);
        try {
            setInsets(root, 0, 0, 0, 16);
            openBar(bar);
            compareBox(box(bar.background), [0, 112, 360, 48], 0.001, "above the inset");
            setInsets(root, 0, 0, 0, 30);
            compareBox(box(bar.background), [0, 112 - 14, 360, 48 + 14], 0.001, "into the inset");
        } finally {
            setInsets(root, 0, 0, 0, 0);
        }
    }

    function test_mirrored() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "actionLabel": "Action",
            "showCloseIcon": true
        });
        // A popup is mirrored with its popup item, which is in the window's overlay, not
        // below the parent item
        const popupItem = bar.background.parent;
        popupItem.LayoutMirroring.enabled = true;
        popupItem.LayoutMirroring.childrenInherit = true;
        verify(bar.mirrored);
        openBar(bar);
        const close = box(bar.closeIconItem);
        // the close icon at the start: 2 + (40 - 24) / 2
        fuzzyCompare(close.x, 10, 0.001, "close icon x");
        const action = box(bar.actionItem);
        fuzzyCompare(action.x, 2 + 40 + 2 + 12, 0.001, "action x");
        const label = box(bar.labelItem);
        fuzzyCompare(label.x + label.width, 360 - 24, 0.001, "label end");
    }

    // The colors: the pixels of the reference (text.enabled.macos.light.png and .dark.png,
    // action.enabled.macos.light.png, close_icon.enabled.macos.light.png) and the
    // generated defaults (snackbar_defaults_m3.g.dart)
    function test_colors_data(): list<var> {
        return [
            {
                "tag": "light",
                "dark": false,
                "background": "#322f35",
                "text": "#f5eff7",
                "action": "#d0bcff"
            },
            {
                "tag": "dark",
                "dark": true,
                "background": "#e6e0e9",
                "text": "#322f35",
                "action": "#6750a4"
            }
        ];
    }

    function test_colors(data: var) {
        const bar = createBar(createStage(Theme.MacOS, data.dark), {
            "actionLabel": "Action",
            "showCloseIcon": true
        });
        openBar(bar);
        const scheme = bar.Theme.colorScheme;
        // backgroundColor: inverseSurface (:18)
        compareColor(bar.backgroundColor, scheme.inverseSurface, "backgroundColor");
        compareColor((bar.background as Rectangle).color, data.background, "container");
        // contentTextStyle: onInverseSurface (:41-42)
        compareColor((bar.labelItem as Text).color, data.text, "label");
        // closeIconColor: onInverseSurface (:61)
        compareColor(bar.closeIconColor, scheme.onInverseSurface, "closeIconColor");
        compareColor((bar.closeIconItem as Icon).color, data.text, "close icon");
        // actionTextColor: inversePrimary in every state (:21-35), the overlay the same
        // (styleFrom(overlayColor:), snack_bar.dart:208-212)
        const action = bar.actionItem.parent as TextButton;
        compareColor((action.labelItem as Text).color, data.action, "action");
        compareColor(action.overlayColor, scheme.inversePrimary, "action overlay");
        compareColor(action.backgroundColor, "#00000000", "action fill");
        // no tint: the color is the container's color (elevation_overlay.dart:31-38)
        compare(bar.elevation, 6);
        // the corners: none on the fixed bar (snack_bar.dart:818-819), 4 on the floating
        compare((bar.background as Rectangle).radius, 0);
        bar.behavior = SnackBar.Floating;
        compare((bar.background as Rectangle).radius, 4);
    }

    function test_colorOverrides() {
        const bar = createBar(createStage(Theme.MacOS, false), {
            "showCloseIcon": true,
            "backgroundColor": "#123456",
            "closeIconColor": "#ff0000"
        });
        openBar(bar);
        compareColor((bar.background as Rectangle).color, "#123456", "container");
        compareColor((bar.closeIconItem as Icon).color, "#ff0000", "close icon");
    }

    // The action: pressed once per showing, after which it is disabled in the same color
    // and the bar leaves (snack_bar.dart:148-157, 213; disabledActionTextColor,
    // snackbar_defaults_m3.g.dart:38)
    function test_action() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "actionLabel": "Action"
        });
        actionSpy.target = bar;
        actionSpy.clear();
        openBar(bar);
        const action = bar.actionItem.parent as TextButton;
        mouseClick(action);
        testCase.skipIfActivationLost();
        compare(actionSpy.count, 1);
        compare(action.enabled, false);
        compareColor((action.labelItem as Text).color, "#d0bcff", "disabled action");
        verify(!bar.opened);
        mouseClick(action);
        testCase.skipIfActivationLost();
        compare(actionSpy.count, 1);
        tryCompare(bar, "visible", false);
        // shown again, it is a new bar with an action that works
        openBar(bar);
        compare(action.enabled, true);
        mouseClick(action);
        testCase.skipIfActivationLost();
        compare(actionSpy.count, 2);
        tryCompare(bar, "visible", false);
        compare(stage.pressesBelow, 0);
    }

    // The close icon hides the bar (snack_bar.dart:726-728)
    function test_closeIcon() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "showCloseIcon": true
        });
        openBar(bar);
        mouseClick(bar.closeIconItem);
        testCase.skipIfActivationLost();
        verify(!bar.opened);
        tryCompare(bar, "visible", false);
        compare(stage.pressesBelow, 0);
    }

    // The action and the close icon get a line of their own when the label of the
    // action, half of the start distance and 24 for the close icon are more than a
    // quarter of the parent's width less 30 (snack_bar.dart:733-761, 798-806). The source
    // has no reference scene for it; the numbers are computed from its layout: a first
    // line of 14 + 20 + 14, a second line as high as its highest button with 14 below it,
    // the label as wide as the bar less 24 at each side (the SizedBox of :799), the
    // buttons at the end with their margins (:763-782).
    function test_overflow_data(): list<var> {
        return [
            {
                "tag": "action and close icon below the threshold, ios",
                "platform": Theme.IOS,
                "label": "Action",
                "close": true,
                "wraps": false
            },
            {
                "tag": "action and close icon above the threshold, ios",
                "platform": Theme.IOS,
                "label": "Actions",
                "close": true,
                "wraps": true,
                "height": 110,
                "button": 48
            },
            {
                "tag": "action and close icon above the threshold, macos",
                "platform": Theme.MacOS,
                "label": "Actions",
                "close": true,
                "wraps": true,
                "height": 102,
                "button": 40
            },
            {
                "tag": "action below the threshold, macos",
                "platform": Theme.MacOS,
                "label": "Undo it all",
                "close": false,
                "wraps": false
            },
            {
                "tag": "action above the threshold, ios",
                "platform": Theme.IOS,
                "label": "Undo it all now",
                "close": false,
                "wraps": true,
                "height": 110,
                "button": 48
            },
            {
                "tag": "action above the threshold, macos",
                "platform": Theme.MacOS,
                "label": "Undo it all now",
                "close": false,
                "wraps": true,
                "height": 94,
                "button": 32
            }
        ];
    }

    function test_overflow(data: var) {
        const bar = createBar(createStage(data.platform, false), {
            "actionLabel": data.label,
            "showCloseIcon": data.close
        });
        openBar(bar);
        const action = bar.actionItem.parent as TextButton;
        // the width the rule counts: the label in labelLarge, 12, and 24 for the icon
        const counted = action.labelItem.implicitWidth + 12 + (data.close ? 24 : 0);
        // the case is on the side of the threshold it is meant for
        compare(counted / 330 > 0.25, data.wraps, "counted " + counted);
        const container = box(bar.background);
        const label = box(bar.labelItem);
        const actionBox = box(action);
        if (!data.wraps) {
            compareBox(container, [0, 112, 360, 48], 0.001, "container");
            fuzzyCompare(label.width, actionBox.x - 12 - 24, 0.001, "label width");
            return;
        }
        compareBox(container, [0, 160 - data.height, 360, data.height], 0.001, "container");
        compareBox(label, [24, 160 - data.height + 14, 312, 20], 0.001, "label");
        // the second line: its buttons centered in it, at its end
        const secondTop = 160 - data.height + 48;
        const close = data.close ? 2 + (data.platform === Theme.IOS ? 48 : 40) + 2 : 0;
        fuzzyCompare(actionBox.x + actionBox.width, 360 - close - 12, 0.001, "action end");
        fuzzyCompare(actionBox.y + actionBox.height / 2, secondTop + data.button / 2, 0.001, "action middle");
        if (data.close) {
            compareBox(box(bar.closeIconItem), [360 - 2 - data.button + (data.button - 24) / 2, secondTop + (data.button - 24) / 2, 24, 24], 0.001, "close icon");
        }
    }

    // The label of the action is measured with the scaler of the MediaQuery
    // (snack_bar.dart:734-742): at the text scale 2 an action that fits beside the text at 1
    // goes to a line of its own
    function test_overflowAtTextScale() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "actionLabel": "Undo it all",
            "showCloseIcon": false
        });
        openBar(bar);
        const action = bar.actionItem.parent as TextButton;
        verify((action.labelItem.implicitWidth + 12) / 330 <= 0.25);
        verify(box(action).y < box(bar.labelItem).y + box(bar.labelItem).height, "beside the text at 1");
        stage.Theme.textScale = 2;
        verify((action.labelItem.implicitWidth + 12) / 330 > 0.25, "counted " + action.labelItem.implicitWidth);
        tryVerify(() => box(action).y >= box(bar.labelItem).y + box(bar.labelItem).height, 1000, "below the text at 2");
    }

    // Opening takes no focus: a text input keeps it and its typing (decision 1 of the
    // port: the source's bar is no route and takes no focus either)
    function test_focusNotStolen() {
        const stage = createStage(Theme.MacOS, false);
        const input = createTemporaryObject(inputComponent, stage) as TextInput;
        input.forceActiveFocus();
        verify(input.activeFocus);
        const bar = createBar(stage, {
            "actionLabel": "Action",
            "showCloseIcon": true
        });
        openBar(bar);
        verify(input.activeFocus);
        keyClick(Qt.Key_A);
        compare(input.text, "a");
    }

    // A stage with two text inputs of the window's Tab order, the first one focused, and
    // an open bar with action and close icon
    function createKeyboardScene(properties: var): var {
        const stage = createStage(Theme.MacOS, false);
        const first = createTemporaryObject(inputComponent, stage) as TextInput;
        const second = createTemporaryObject(inputComponent, stage, {
            "y": 30
        }) as TextInput;
        first.forceActiveFocus();
        const bar = createBar(stage, Object.assign({
            "actionLabel": "Action",
            "showCloseIcon": true
        }, properties));
        actionSpy.target = bar;
        actionSpy.clear();
        openBar(bar);
        const action = bar.actionItem ? bar.actionItem.parent as TextButton : null;
        const close = bar.closeIconItem ? buttonOf(bar.closeIconItem) as IconButton : null;
        return {
            "bar": bar,
            "first": first,
            "second": second,
            "action": action,
            "close": close,
            "focused": () => action?.activeFocus ? "action" : close?.activeFocus ? "close" : first.activeFocus ? "first" : second.activeFocus ? "second" : "other"
        };
    }

    // Tab from the window's content does not enter a popup that is not modal and takes no
    // focus (Qt 6.11.3): the source puts the bar's buttons into the screen's order, here
    // they are reached by a click or by an app that gives them the focus. A known
    // difference; opening takes no focus.
    function test_tabFromTheContentStaysThere() {
        const scene = createKeyboardScene({});
        const reached = [];
        for (let i = 0; i < 3; ++i) {
            keyClick(Qt.Key_Tab);
            reached.push(scene.focused());
        }
        compare(reached.join(), "second,first,second");
    }

    // Inside the bar Tab goes from the action to the close icon and then out again: to
    // the item after the one that had the focus before the bar's buttons got it. Backtab
    // on the first button goes back to that item. Nothing is triggered on the way.
    function test_tabLeavesTheBar() {
        const scene = createKeyboardScene({});
        scene.close.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Backtab);
        compare(scene.focused(), "action");
        keyClick(Qt.Key_Backtab);
        compare(scene.focused(), "first");
        scene.action.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Tab);
        compare(scene.focused(), "close");
        keyClick(Qt.Key_Tab);
        compare(scene.focused(), "second");
        // the item before the bar is now the second input
        scene.action.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Backtab);
        compare(scene.focused(), "second");
        compare(actionSpy.count, 0);
        verify(scene.bar.opened);
    }

    function test_tabLeavesTheBarWithOneButton_data(): list<var> {
        return [
            {
                "tag": "action",
                "properties": {
                    "showCloseIcon": false
                },
                "button": "action"
            },
            {
                "tag": "close icon",
                "properties": {
                    "actionLabel": ""
                },
                "button": "close"
            }
        ];
    }

    function test_tabLeavesTheBarWithOneButton(data: var) {
        const scene = createKeyboardScene(data.properties);
        scene[data.button].forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Backtab);
        compare(scene.focused(), "first");
        scene[data.button].forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Tab);
        compare(scene.focused(), "second");
        verify(scene.bar.opened);
    }

    // The action works from the keyboard; the bar that leaves gives the focus back to the
    // item that had it before
    function test_focusComesBackAfterTheAction() {
        const scene = createKeyboardScene({});
        scene.action.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        compare(actionSpy.count, 1);
        compare(scene.focused(), "first");
        tryCompare(scene.bar, "visible", false);
        compare(scene.focused(), "first");
    }

    function test_focusComesBackAfterTheCloseIcon() {
        const scene = createKeyboardScene({});
        scene.second.forceActiveFocus();
        scene.close.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        tryCompare(scene.bar, "visible", false);
        compare(scene.focused(), "second");
    }

    function test_focusComesBackAfterTheTime() {
        const scene = createKeyboardScene({
            "duration": 200,
            "persist": false
        });
        scene.close.forceActiveFocus(Qt.TabFocusReason);
        tryCompare(scene.bar, "visible", false);
        compare(scene.focused(), "first");
    }

    // A bar that closes without having the focus leaves the focus where it is
    function test_closingWithoutFocusChangesNothing() {
        const scene = createKeyboardScene({});
        scene.second.forceActiveFocus();
        scene.bar.close();
        tryCompare(scene.bar, "visible", false);
        compare(scene.focused(), "second");
    }

    // What lies beside the bar is used as before; a press on the bar stays on it
    function test_pressesBeside() {
        const stage = createStage(Theme.MacOS, false);
        mouseClick(stage, 180, 50);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 1, "without a bar");
        stage.pressesBelow = 0;
        const bar = createBar(stage, {});
        openBar(bar);
        mouseClick(stage, 180, 50);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 1);
        mouseClick(stage, 180, 111);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 2);
        mouseClick(stage, 180, 136);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 2);
    }

    // While the bar leaves, what lies beside it is used as before, and the bar itself
    // still takes the pointer: the source puts nothing that ignores pointers around the
    // leaving bar, whose Dismissible takes the presses of its box (snack_bar.dart:855-868,
    // 874-901), and an action that was not pressed yet still works then: _handlePressed
    // calls onPressed and hideCurrentSnackBar(), which only runs the exit on
    // (snack_bar.dart:146-157; scaffold.dart:484-504). The exit takes 250 ms; the clicks
    // come 50 ms after it began.
    function test_pointerWhileLeaving() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "actionLabel": "Action"
        });
        actionSpy.target = bar;
        actionSpy.clear();
        openBar(bar);
        bar.close();
        wait(50);
        verify(bar.visible);
        // beside it
        mouseClick(stage, 180, 50);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 1);
        // on the bar, at the start of its text, low enough to be on what is left of it
        mouseClick(stage, 30, 155);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 1);
        // the action, where it can still be seen
        const action = bar.actionItem.parent as TextButton;
        const actionBox = box(action);
        const top = Math.max(actionBox.y, bar.y + 1);
        verify(top < actionBox.y + actionBox.height - 1, "the action is still there");
        mouseClick(stage, actionBox.x + actionBox.width / 2, (top + actionBox.y + actionBox.height) / 2);
        testCase.skipIfActivationLost();
        compare(actionSpy.count, 1);
        compare(stage.pressesBelow, 1);
        verify(bar.visible);
        tryCompare(bar, "visible", false);
        compare(actionSpy.count, 1);

        // left by its action, the action is not pressed a second time
        openBar(bar);
        mouseClick(action);
        testCase.skipIfActivationLost();
        compare(actionSpy.count, 2);
        wait(50);
        verify(bar.visible);
        const again = box(action);
        const againTop = Math.max(again.y, bar.y + 1);
        mouseClick(stage, again.x + again.width / 2, (againTop + again.y + again.height) / 2);
        testCase.skipIfActivationLost();
        compare(actionSpy.count, 2);
        compare(stage.pressesBelow, 1);
        // and beside it a click arrives
        mouseClick(stage, 180, 50);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 2);
        tryCompare(bar, "visible", false);
    }

    // The floating bar's margin belongs to it: the source's Dismissible takes the presses
    // of its whole box when no margin is given (HitTestBehavior.opaque,
    // snack_bar.dart:859-862)
    function test_pressesBesideFloating() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {
            "behavior": SnackBar.Floating
        });
        openBar(bar);
        mouseClick(stage, 180, 90);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 1);
        mouseClick(stage, 5, 155);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 1);
        mouseClick(stage, 180, 126);
        testCase.skipIfActivationLost();
        compare(stage.pressesBelow, 1);
    }

    // The bar closes by nothing beside it (closePolicy NoAutoClose)
    function test_staysOpenOnPressBesideAndEscape() {
        const stage = createStage(Theme.MacOS, false);
        const bar = createBar(stage, {});
        openBar(bar);
        mouseClick(stage, 180, 50);
        testCase.skipIfActivationLost();
        keyClick(Qt.Key_Escape);
        verify(bar.opened);
    }

    function test_popupProperties() {
        const bar = createBar(createStage(Theme.MacOS, false), {});
        compare(bar.popupType, T.Popup.Item);
        compare(bar.modal, false);
        compare(bar.focus, false);
        compare(bar.closePolicy, T.Popup.NoAutoClose);
        // persist follows the action (snack_bar.dart:323) and duration is 4000
        // (snack_bar.dart:31)
        compare(bar.persist, false);
        compare(bar.duration, 4000);
        bar.actionLabel = "Action";
        compare(bar.persist, true);
        compare(bar.behavior, SnackBar.Fixed);
        compare(bar.showCloseIcon, false);
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: barComponent

        SnackBar {
            content: "Supporting text"
        }
    }

    Component {
        id: inputComponent

        TextInput {
            width: 100
            height: 20
            activeFocusOnTab: true
        }
    }

    SignalSpy {
        id: buttonSpy

        signalName: "actionButtonChanged"
    }

    SignalSpy {
        id: actionSpy

        signalName: "actionPressed"
    }

    FontLoader {
        id: regular

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
        id: medium

        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Medium.ttf")
    }
}
