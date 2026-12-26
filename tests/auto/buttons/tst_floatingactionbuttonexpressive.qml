// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// FloatingActionButton, the extended form, with Theme.Material3Expressive: what the source
// builds then (floating_action_button.dart:536-541, 553-608) with its Expressive defaults
// (generated/fab_defaults_m3e.g.dart; the references E below are lines of it): the padding,
// the text style, the state layer in the foreground color, the shadow's color, and what
// stays as with Material 3: the height, the shape, the elevations, the look of a disabled
// button. That with Theme.Material3 the button is what it was.
//
// What Material 3 is: tst_floatingactionbutton.qml. What moves:
// tst_floatingactionbuttonmotion.cpp.
//
// The label is set in Roboto, the family of the reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // What QFont makes of a letter spacing leaves the width of "Label" a little below the
    // source's
    readonly property real textTolerance: 0.12

    component Stage: Item {
        width: 380
        height: 280
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
        Theme.styleVariant: Theme.Material3Expressive
    }

    function createStage(platform: int, dark: bool, expressive: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
        return stage;
    }

    function createButton(stage: Item, iconName: string, properties: var): FloatingActionButton {
        const button = createTemporaryObject(buttonComponent, stage, properties) as FloatingActionButton;
        verify(button);
        button.icon.name = iconName;
        return button;
    }

    // The box of a part in the button's coordinates
    function box(button: Item, part: Item): rect {
        return part.mapToItem(button, Qt.rect(0, 0, part.width, part.height));
    }

    function compareBox(actual: rect, x: real, y: real, width: real, height: real, what: string) {
        fuzzyCompare(actual.x, x, textTolerance, what + " x");
        fuzzyCompare(actual.y, y, 0.001, what + " y");
        fuzzyCompare(actual.width, width, textTolerance, what + " width");
        fuzzyCompare(actual.height, height, 0.001, what + " height");
    }

    function containerOf(button: FloatingActionButton): ButtonContainer {
        return button.background as ButtonContainer;
    }

    function inkLayer(container: ButtonContainer, index: int): StateLayer {
        return container.ink !== null ? container.ink.children[index] as StateLayer : null;
    }

    function measures(button: FloatingActionButton): var {
        const container = testCase.containerOf(button);
        const label = button.labelItem as Text;
        const icon = button.iconItem as Icon;
        const b = testCase.box(button, container);
        return {
            "size": [button.width, button.height],
            "container": [b.x, b.y, b.width, b.height],
            "paddings": [button.leftPadding, button.rightPadding, button.topPadding, button.bottomPadding],
            "label": [testCase.box(button, label).x, testCase.box(button, label).y, label.width, label.height, label.font.pixelSize, label.font.weight, label.font.letterSpacing, "" + label.color],
            "icon": icon !== null ? [testCase.box(button, icon).x, testCase.box(button, icon).y, icon.size, "" + icon.color] : [],
            "fill": "" + container.color,
            "overlay": ["" + container.overlayColor, "" + container.pressedOverlayColor, "" + container.rippleColor, container.pressedOpacity, container.hoverOpacity, container.focusOpacity],
            "radius": container.radius,
            "elevation": container.elevation,
            "shadow": "" + container.shadowColor
        };
    }

    // The same size on every platform: the Expressive defaults have the standard density
    // (E 133), and the button is higher than a padded tap target
    function test_sizes_data(): list<var> {
        return [
            {
                "tag": "ios",
                "platform": Theme.IOS
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS
            },
            {
                "tag": "android",
                "platform": Theme.Android
            }
        ];
    }

    function test_sizes(data) {
        const stage = createStage(data.platform, false, true);
        const button = createButton(stage, "add", {});
        const label = button.labelItem as Text;
        // textStyle: titleMedium (E 31-32; generated/typography_defaults_m3.g.dart:82-88):
        // 16, medium, a line of 24, letters 0.15 apart
        compare(label.font.pixelSize, 16);
        compare(label.font.weight, Font.Medium);
        // (a QFont keeps a spacing in 64ths of a pixel)
        fuzzyCompare(label.font.letterSpacing, 0.15, 0.01);
        compare(label.height, 24);
        compare(label.fontInfo.family, "Roboto");
        // "Label" in that style, as the reference has it
        // (tools/golden/reference/floating_action_button/expressive_icon.enabled.ios.light.json)
        fuzzyCompare(label.width, 39.742, textTolerance);

        // padding: 16 at the start and at the end, with an icon too (E 84-87); iconSize 24
        // (E 105-110) and the gap 8 (E 28); minimumSize and maximumSize: 56 high (E 89-103)
        compare(button.leftPadding, 16);
        compare(button.rightPadding, 16);
        compare(button.topPadding, 0);
        compare(button.bottomPadding, 0);
        const width = 16 + 24 + 8 + label.width + 16;
        fuzzyCompare(button.width, width, 0.001);
        compare(button.height, 56);
        compareBox(box(button, button.background), 0, 0, width, 56, "container");
        compareBox(box(button, button.iconItem), 16, 16, 24, 24, "icon");
        compareBox(box(button, label), 48, 16, label.width, 24, "label");
        compare((button.iconItem as Icon).size, 24);
        // shape: a rounded rectangle with corners of 16 (E 124-126), in every state
        compare(containerOf(button).radius, 16);
        compare(containerOf(button).expressive, false);

        // the label alone: 16 + the label + 16
        button.icon.name = "";
        compare(button.iconItem, null);
        compare(button.leftPadding, 16);
        fuzzyCompare(button.width, 32 + label.width, 0.001);
        compare(button.height, 56);
        compareBox(box(button, button.labelItem), 16, 16, label.width, 24, "label alone");
    }

    // The tap target is 48 wide at least on every platform where the theme pads it, and the
    // theme's tap target size is the one that counts (E 136), as with Material 3
    function test_narrowContainer() {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton(stage, "", {
            "text": "I"
        });
        const own = 32 + button.labelItem.width;
        verify(own < 48);
        compare(button.width, 48);
        compareBox(box(button, button.background), (48 - own) / 2, 0, own, 56, "container");
        button.width = 60;
        compareBox(box(button, button.background), 0, 0, 60, 56, "container with a width");
        button.width = undefined;
        stage.Theme.platform = Theme.MacOS;
        fuzzyCompare(button.width, own, 0.001);
        compareBox(box(button, button.background), 0, 0, own, 56, "container that is not padded");
    }

    // The content keeps its size in a button that is given less width, and stands in the
    // middle of the room inside the paddings, which are the same at both sides
    // (floating_action_button.dart:570-579, 934-989; button_style_button.dart:563-572)
    function test_narrowButtonKeepsItsContent() {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton(stage, "add", {
            "text": "A label that is long"
        });
        const label = box(button, button.labelItem);
        const content = 24 + 8 + label.width;
        button.width = 100;
        compare(button.labelItem.width, label.width);
        fuzzyCompare(box(button, button.iconItem).x, (100 - content) / 2, 0.001);
        compare(button.height, 56);
    }

    function test_colors_data(): list<var> {
        return [
            {
                "tag": "light",
                "dark": false
            },
            {
                "tag": "dark",
                "dark": true
            }
        ];
    }

    function compareColors(button: FloatingActionButton) {
        const scheme = button.Theme.colorScheme;
        const container = containerOf(button);
        // E 35-45
        compare(button.foregroundColor, scheme.onPrimaryContainer);
        compare(button.backgroundColor, scheme.primaryContainer);
        compare(container.color, scheme.primaryContainer);
        // the icon's color follows a change over 200 ms as the label's does
        // (button_style_button.dart:578-582), where Material 3 has it at once
        tryVerify(() => Qt.colorEqual((button.iconItem as Icon).color, scheme.onPrimaryContainer));
        tryVerify(() => Qt.colorEqual((button.labelItem as Text).color, scheme.onPrimaryContainer));
        // overlayColor: the foreground color at 0.1 pressed, 0.08 hovered, 0.1 focused
        // (E 48-61), and no highlight of the theme under it
        // (button_style_button.dart:594-595)
        compare(container.overlayColor, scheme.onPrimaryContainer);
        compare(container.pressedOverlayColor, scheme.onPrimaryContainer);
        compare(container.rippleColor, scheme.onPrimaryContainer);
        compare(container.pressedOpacity, 0.1);
        compare(container.hoverOpacity, 0.08);
        compare(container.focusOpacity, 0.1);
        // shadowColor: the scheme's shadow (E 64)
        compare(container.shadowColor, scheme.shadow);
    }

    function test_colors(data) {
        const stage = createStage(Theme.IOS, data.dark, true);
        const button = createButton(stage, "add", {});
        compareColors(button);
        stage.Theme.brightness = data.dark ? Theme.Light : Theme.Dark;
        compareColors(button);
        stage.Theme.colorSchemeSeed = "#006400";
        compareColors(button);
    }

    // The colors of an app hold for the label, the icon and the fill, and the state layer
    // follows the foreground color (E 50-59, floating_action_button.dart:848-856), which it
    // does not with Material 3
    function test_ownColors() {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton(stage, "add", {
            "foregroundColor": "#80ffffff",
            "backgroundColor": "#006400"
        });
        const container = containerOf(button);
        compare((button.labelItem as Text).color, Qt.color("#80ffffff"));
        compare((button.iconItem as Icon).color, Qt.color("#80ffffff"));
        compare(container.color, Qt.color("#006400"));
        // withValues(alpha:) replaces the alpha the color has
        compare(container.overlayColor, Qt.color("#ffffff"));
        compare(container.pressedOverlayColor, Qt.color("#ffffff"));
        compare(container.rippleColor, Qt.color("#ffffff"));
        compare(container.pressedOpacity, 0.1);

        // a foreground color that is fully transparent has a state layer as well: the
        // alpha is replaced, whatever it was (E 52, 55, 58)
        button.foregroundColor = "#00ff0000";
        compare(container.overlayColor, Qt.color("#ff0000"));
        compare(container.pressedOverlayColor, Qt.color("#ff0000"));
        compare(container.rippleColor, Qt.color("#ff0000"));
    }

    // elevation: 6, and 8 under a mouse; a press counts before a hover (E 71-81). The press
    // is one state layer in the foreground color, with its ripple, and the shape stays
    function test_statesOfAMouse() {
        const stage = createStage(Theme.IOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(stage, "add", {
            "x": 20,
            "y": 20
        });
        const container = containerOf(button);
        compare(container.elevation, 6);
        compare(container.ink, null);
        mouseMove(button, 30, 28);
        tryCompare(container, "hovered", true);
        compare(container.elevation, 8);
        compare(inkLayer(container, 0).color, scheme.onPrimaryContainer);
        mousePress(button, 30, 28);
        compare(container.elevation, 6);
        verify(inkLayer(container, 0).pressed);
        verify(!inkLayer(container, 1).pressed);
        compare(inkLayer(container, 0).rippleColor, scheme.onPrimaryContainer);
        compare(inkLayer(container, 0).pressedOpacity, 0.1);
        compare(container.radius, 16);
        compare(container.shapeMotion, null);
        mouseRelease(button, 30, 28);
        compare(container.elevation, 8);
        mouseMove(stage, 300, 250);
        tryCompare(container, "hovered", false);
        compare(container.elevation, 6);
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        compare(container.elevation, 6);
    }

    // There is no disabled look: the colors stay (E 35-45, WidgetState.any) and the
    // elevation is the one at rest (E 75)
    function test_disabled() {
        const stage = createStage(Theme.MacOS, false, true);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(stage, "add", {
            "x": 20,
            "y": 20,
            "enabled": false
        });
        const container = containerOf(button);
        compare((button.labelItem as Text).color, scheme.onPrimaryContainer);
        compare((button.iconItem as Icon).color, scheme.onPrimaryContainer);
        compare(container.color, scheme.primaryContainer);
        compare(container.elevation, 6);
        mouseMove(button, 30, 28);
        mouseClick(button, 30, 28);
        verify(!container.hovered);
        compare(container.elevation, 6);
        compare(container.ink, null);
    }

    function test_materialThreeIsUnchanged_data(): list<var> {
        const rows = [];
        for (const platform of [Theme.IOS, Theme.MacOS]) {
            for (const dark of [false, true]) {
                rows.push({
                    "tag": (platform === Theme.IOS ? "ios" : "macos") + (dark ? ", dark" : ", light"),
                    "platform": platform,
                    "dark": dark
                });
            }
        }
        return rows;
    }

    // With Theme.Material3 the button is what it was (generated/fab_defaults_m3.g.dart): its
    // numbers, and the two colors of its press
    function test_materialThreeIsUnchanged(data) {
        const stage = createStage(data.platform, data.dark, false);
        const scheme = stage.Theme.colorScheme;
        const button = createButton(stage, "add", {});
        const container = containerOf(button);
        const label = button.labelItem as Text;
        compare(button.leftPadding, 16);
        compare(button.rightPadding, 20);
        compare(label.font.pixelSize, 14);
        compare(label.height, 20);
        fuzzyCompare(button.width, 102.618, textTolerance);
        compare(button.height, 56);
        compare(container.radius, 16);
        compare(container.overlayColor, scheme.onPrimaryContainer);
        compare(container.pressedOverlayColor, Qt.color(data.dark ? "#40cccccc" : "#66bcbcbc"));
        compare(container.pressedOpacity, 1);
        fuzzyCompare(container.rippleColor.a, 0.1, 0.002);
        compare(container.shadowColor, Qt.color("#000000"));
        compare(container.elevation, 6);
        button.icon.name = "";
        compare(button.leftPadding, 20);
        // the state layer does not follow a color of the app
        button.foregroundColor = "#ffffff";
        compare(container.overlayColor, scheme.onPrimaryContainer);
    }

    // The level is the theme's and changes with it, while the button is there
    function test_themeChanges() {
        const stage = createStage(Theme.IOS, false, false);
        const button = createButton(stage, "add", {});
        const before = measures(button);
        compare(button.rightPadding, 20);
        stage.Theme.styleVariant = Theme.Material3Expressive;
        compare(button.rightPadding, 16);
        compare((button.labelItem as Text).font.pixelSize, 16);
        compare((button.labelItem as Text).height, 24);
        compare(containerOf(button).pressedOpacity, 0.1);
        compare(containerOf(button).radius, 16);
        stage.Theme.styleVariant = Theme.Material3;
        compare(measures(button), before);
    }

    // A button that is made without a parent comes to the level of its theme when it is
    // given one
    function test_parentedLater() {
        const stage = createStage(Theme.IOS, false, true);
        const button = buttonComponent.createObject(null) as FloatingActionButton;
        verify(button);
        button.icon.name = "add";
        compare(button.rightPadding, 20);
        button.parent = stage;
        compare(button.rightPadding, 16);
        compare((button.labelItem as Text).font.pixelSize, 16);
        compare(containerOf(button).radius, 16);
        button.destroy();
    }

    // A radius the app gives the container stays in both levels
    function test_radiusOfTheApp() {
        const stage = createStage(Theme.IOS, false, true);
        const button = createButton(stage, "add", {});
        const container = containerOf(button);
        container.radius = 28;
        mousePress(button);
        compare(container.radius, 28);
        mouseRelease(button);
        stage.Theme.styleVariant = Theme.Material3;
        compare(container.radius, 28);
    }

    name: "FloatingActionButtonExpressive"
    when: windowShown
    width: 400
    height: 300

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Medium.ttf")
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: buttonComponent

        FloatingActionButton {
            text: "Label"
        }
    }
}
