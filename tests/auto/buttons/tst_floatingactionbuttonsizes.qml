// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// FloatingActionButton, the regular, the small and the large form, in both levels: the
// source's unnamed constructor, FloatingActionButton.small and FloatingActionButton.large
// (floating_action_button.dart:119, 164, 207) with the Material 3 defaults
// (generated/fab_defaults_m3.g.dart; the references M below are lines of it) and with the
// Material 3 Expressive defaults (generated/fab_defaults_m3e.g.dart; the references E). The
// sizes are also those the original measures in the scenes floating_action_button/regular,
// small, large and expressive_... of tools/golden.
//
// The extended form: tst_floatingactionbutton.qml and tst_floatingactionbuttonexpressive.qml.
TestCase {
    id: testCase

    component Stage: Item {
        width: 380
        height: 280
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
    }

    function createStage(platform: int, dark: bool, expressive: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = dark ? Theme.Dark : Theme.Light;
        stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
        return stage;
    }

    function createButton(stage: Item, type: int, properties: var): FloatingActionButton {
        const button = createTemporaryObject(buttonComponent, stage, properties) as FloatingActionButton;
        verify(button);
        button.type = type;
        return button;
    }

    // The box of a part in the button's coordinates
    function box(button: Item, part: Item): rect {
        return part.mapToItem(button, Qt.rect(0, 0, part.width, part.height));
    }

    function compareBox(actual: rect, x: real, y: real, width: real, height: real, what: string) {
        fuzzyCompare(actual.x, x, 0.001, what + " x");
        fuzzyCompare(actual.y, y, 0.001, what + " y");
        fuzzyCompare(actual.width, width, 0.001, what + " width");
        fuzzyCompare(actual.height, height, 0.001, what + " height");
    }

    function containerOf(button: FloatingActionButton): ButtonContainer {
        return button.background as ButtonContainer;
    }

    function iconOf(button: FloatingActionButton): Icon {
        return button.iconItem as Icon;
    }

    // The source's _FloatingActionButtonType, in its order (floating_action_button.dart:39).
    // The button is the extended one unless it is told otherwise, as it was the only one.
    function test_types() {
        compare(FloatingActionButton.Regular, 0);
        compare(FloatingActionButton.Small, 1);
        compare(FloatingActionButton.Large, 2);
        compare(FloatingActionButton.Extended, 3);
        const stage = createStage(Theme.IOS, false, false);
        const button = createTemporaryObject(buttonComponent, stage) as FloatingActionButton;
        compare(button.type, FloatingActionButton.Extended);
    }

    function test_sizes_data(): list<var> {
        const rows = [];
        const types = [
            {
                "name": "regular",
                "type": FloatingActionButton.Regular,
                // sizeConstraints (M:18); minimumSize and maximumSize (E:90, 98)
                "side": 56,
                // iconSize (M:62; E:106)
                "icon": 24,
                // shape (M:46-48; E:115-117)
                "radius": 16
            },
            {
                "name": "small",
                "type": FloatingActionButton.Small,
                // smallSizeConstraints (M:19); E:91, 99
                "side": 40,
                // M:63; E:107
                "icon": 24,
                // M:49-51; E:118-120
                "radius": 12
            },
            {
                "name": "large",
                "type": FloatingActionButton.Large,
                // largeSizeConstraints (M:20); E:92, 100
                "side": 96,
                // M:64; E:108
                "icon": 36,
                // M:52-54; E:121-123
                "radius": 28
            }
        ];
        const platforms = [
            {
                "name": "ios",
                "platform": Theme.IOS,
                "padded": true
            },
            {
                "name": "android",
                "platform": Theme.Android,
                "padded": true
            },
            {
                "name": "macos",
                "platform": Theme.MacOS,
                "padded": false
            }
        ];
        for (const expressive of [false, true]) {
            for (const type of types) {
                for (const platform of platforms) {
                    rows.push({
                        "tag": (expressive ? "expressive " : "") + type.name + " " + platform.name,
                        "expressive": expressive,
                        "type": type.type,
                        "side": type.side,
                        "icon": type.icon,
                        "radius": type.radius,
                        "platform": platform.platform,
                        "padded": platform.padded
                    });
                }
            }
        }
        return rows;
    }

    // A square container with the icon in its middle. The tap target is the theme's in both
    // levels (button.dart:420-437; E:136): where it is padded, a button is at least 48, which
    // only the small one is below, and the container lies in its middle.
    function test_sizes(data) {
        const stage = createStage(data.platform, false, data.expressive);
        const button = createButton(stage, data.type, {});
        const side = data.padded ? Math.max(48, data.side) : data.side;
        const inset = (side - data.side) / 2;
        compare(button.width, side);
        compare(button.height, side);
        compare(button.implicitWidth, side);
        compare(button.implicitHeight, side);
        compareBox(box(button, button.background), inset, inset, data.side, data.side, "container");
        const iconInset = inset + (data.side - data.icon) / 2;
        compareBox(box(button, button.iconItem), iconInset, iconInset, data.icon, data.icon, "icon");
        compare(iconOf(button).size, data.icon);
        compare(containerOf(button).radius, data.radius);
        // no padding (button.dart:69; E:83-86)
        compare(button.leftPadding, 0);
        compare(button.rightPadding, 0);
        compare(button.topPadding, 0);
        compare(button.bottomPadding, 0);
        // no label: only the extended button has one (floating_action_button.dart:152, 195, 238)
        compare(button.labelItem, null);

        // neither level gives it the theme's density, which is compact on the desktop
        // (button.dart:70; E:133)
        if (data.platform === Theme.MacOS)
            verify(stage.Theme.visualDensity.baseSizeAdjustment.y < 0);
    }

    // A text does not show and does not make the button wider: the label is the extended
    // button's (floating_action_button.dart:152, 195, 238)
    function test_textIsNotShown_data(): list<var> {
        return [
            {
                "tag": "Material 3",
                "expressive": false
            },
            {
                "tag": "Material 3 Expressive",
                "expressive": true
            }
        ];
    }

    function test_textIsNotShown(data) {
        const stage = createStage(Theme.MacOS, false, data.expressive);
        const button = createButton(stage, FloatingActionButton.Regular, {
            "text": "A label that is long"
        });
        compare(button.labelItem, null);
        compare(button.width, 56);
        compare(button.height, 56);
        compareBox(box(button, button.iconItem), 16, 16, 24, 24, "icon");
        // and without an icon the button is as large, and empty
        button.icon.name = "";
        compare(button.iconItem, null);
        compare(button.width, 56);
        compare(button.height, 56);
    }

    // A size the app gives is the container's (button_style_button.dart:725-730)
    function test_givenASize() {
        const stage = createStage(Theme.IOS, false, false);
        const button = createButton(stage, FloatingActionButton.Small, {});
        compare(button.width, 48);
        button.width = 64;
        button.height = 64;
        compareBox(box(button, button.background), 0, 0, 64, 64, "container with a size");
        compareBox(box(button, button.iconItem), 20, 20, 24, 24, "icon in it");
        button.width = undefined;
        button.height = undefined;
        compareBox(box(button, button.background), 4, 4, 40, 40, "container again");
    }

    // From one form to the other and back: each is what it is when made so
    function test_typeChanges_data(): list<var> {
        return test_textIsNotShown_data();
    }

    function test_typeChanges(data) {
        const stage = createStage(Theme.MacOS, false, data.expressive);
        const extended = createTemporaryObject(buttonComponent, stage, {
            "text": "Label"
        }) as FloatingActionButton;
        const button = createTemporaryObject(buttonComponent, stage, {
            "text": "Label"
        }) as FloatingActionButton;
        const width = extended.width;
        verify(width > 56);
        compare(button.width, width);

        button.type = FloatingActionButton.Large;
        compare(button.width, 96);
        compare(button.height, 96);
        compare(button.labelItem, null);
        compare(iconOf(button).size, 36);
        compare(containerOf(button).radius, 28);
        compare(button.leftPadding, 0);

        button.type = FloatingActionButton.Small;
        compare(button.width, 40);
        compare(button.height, 40);
        compare(iconOf(button).size, 24);
        compare(containerOf(button).radius, 12);

        button.type = FloatingActionButton.Extended;
        compare(button.width, width);
        compare(button.height, 56);
        verify(button.labelItem !== null);
        compare(iconOf(button).size, 24);
        compare(containerOf(button).radius, 16);
        compare(button.leftPadding, extended.leftPadding);
        compare(button.rightPadding, extended.rightPadding);
        compareBox(box(button, button.background), 0, 0, width, 56, "container");
        compareBox(box(button, button.iconItem), 16, 16, 24, 24, "icon");
    }

    function test_colors_data(): list<var> {
        const rows = [];
        for (const type of [FloatingActionButton.Regular, FloatingActionButton.Small, FloatingActionButton.Large]) {
            for (const dark of [false, true]) {
                for (const expressive of [false, true]) {
                    rows.push({
                        "tag": ["regular", "small", "large"][type] + (dark ? " dark" : " light") + (expressive ? " expressive" : ""),
                        "type": type,
                        "dark": dark,
                        "expressive": expressive,
                        // theme_data.dart:597
                        "highlight": dark ? "#40cccccc" : "#66bcbcbc"
                    });
                }
            }
        }
        return rows;
    }

    // The colors do not depend on the form: those of the extended button in each level
    function test_colors(data) {
        const stage = createStage(Theme.IOS, data.dark, data.expressive);
        const button = createButton(stage, data.type, {});
        const scheme = button.Theme.colorScheme;
        const container = containerOf(button);
        // M:34, 36; E:35-45
        compare(button.foregroundColor, scheme.onPrimaryContainer);
        compare(button.backgroundColor, scheme.primaryContainer);
        compare(container.color, scheme.primaryContainer);
        compare(iconOf(button).color, scheme.onPrimaryContainer);
        // M:40-42; E:48-61
        compare(container.overlayColor, scheme.onPrimaryContainer);
        compare(container.hoverOpacity, 0.08);
        compare(container.focusOpacity, 0.1);
        if (data.expressive) {
            // no highlight under the ripple (button_style_button.dart:594-595), E:51-53
            compare(container.pressedOverlayColor, scheme.onPrimaryContainer);
            compare(container.rippleColor, scheme.onPrimaryContainer);
            compare(container.pressedOpacity, 0.1);
            // E:64
            compare(container.shadowColor, scheme.shadow);
        } else {
            // theme_data.dart:597, ink_well.dart:1076; M:38
            compare(container.pressedOverlayColor, Qt.color(data.highlight));
            compare(container.pressedOpacity, 1);
            fuzzyCompare(container.rippleColor.a, 0.1, 0.002);
            verify(Qt.colorEqual(Qt.alpha(container.rippleColor, 1), scheme.onPrimaryContainer));
            // theme_data.dart:565
            compare(container.shadowColor, Qt.color("#000000"));
        }
        // M:13-16; E:71-81
        compare(container.elevation, 6);

        // the app's colors: the icon and the fill
        button.foregroundColor = "#102030";
        button.backgroundColor = "#405060";
        // at once with Material 3, over 200 ms with Expressive (button.dart:410-411,
        // button_style_button.dart:578-582)
        if (!data.expressive)
            compare(iconOf(button).color, Qt.color("#102030"));
        tryCompare(iconOf(button), "color", Qt.color("#102030"));
        compare(container.color, Qt.color("#405060"));
        // the state layer keeps the default's color with Material 3
        // (floating_action_button.dart:635-640) and takes the app's with Expressive (E:50-59)
        compare(container.overlayColor, data.expressive ? Qt.color("#102030") : scheme.onPrimaryContainer);
    }

    // A mouse raises it, a press counts before the hover (button.dart:332-348; E:71-81), and a
    // disabled button looks like an enabled one (floating_action_button.dart:55-59, 647-651;
    // E:35-45, 75)
    function test_statesOfAMouse_data(): list<var> {
        return test_textIsNotShown_data();
    }

    function test_statesOfAMouse(data) {
        const stage = createStage(Theme.MacOS, false, data.expressive);
        const button = createButton(stage, FloatingActionButton.Large, {
            "x": 20,
            "y": 20
        });
        const container = containerOf(button);
        clicks.target = button;
        clicks.clear();
        mouseMove(stage, 300, 250);
        verify(!container.hovered);
        compare(container.elevation, 6);
        mouseMove(button, 48, 48);
        tryCompare(container, "hovered", true);
        compare(container.elevation, 8);
        mouseClick(button, 48, 48);
        compare(clicks.count, 1);
        mouseMove(stage, 300, 250);
        tryCompare(container, "hovered", false);

        button.enabled = false;
        const scheme = stage.Theme.colorScheme;
        compare(iconOf(button).color, scheme.onPrimaryContainer);
        compare(container.color, scheme.primaryContainer);
        compare(container.elevation, 6);
        mouseMove(button, 48, 48);
        mouseClick(button, 48, 48);
        verify(!container.hovered);
        compare(clicks.count, 1);
    }

    // The padded tap target of a small button takes the tap beside its container
    function test_tapBesideTheContainer() {
        const stage = createStage(Theme.IOS, false, false);
        const button = createButton(stage, FloatingActionButton.Small, {
            "x": 20,
            "y": 20
        });
        clicks.target = button;
        clicks.clear();
        compare(button.width, 48);
        const touch = touchEvent(button);
        touch.press(0, button, 2, 2).commit();
        touch.release(0, button, 2, 2).commit();
        compare(clicks.count, 1);
    }

    name: "FloatingActionButtonSizes"
    when: windowShown
    width: 400
    height: 300

    SignalSpy {
        id: clicks

        signalName: "clicked"
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: buttonComponent

        FloatingActionButton {
            icon.name: "add"
        }
    }
}
