// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// FloatingActionButton, the extended form: its sizes with and without an icon, a label too
// long for it, its colors, the place an app gives it, mouse, finger and keyboard. What moves
// is in tst_floatingactionbuttonmotion.cpp, the role and the name in
// tst_floatingactionbuttonaccessible.cpp.
//
// The label is set in Roboto, the family of the reference, loaded from tools/golden/fonts.
TestCase {
    id: testCase

    // What QFont makes of the letter spacing 0.1 of labelLarge leaves the width of "Label" a
    // few hundredths below the 34.618 of the source
    readonly property real textTolerance: 0.1

    // A press in a real window is given up when another application becomes active meanwhile
    // (tst_buttons.qml)
    property bool activationLost: false

    component Stage: Item {
        width: 380
        height: 280
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
    }

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
        clicks.target = null;
        clicks.clear();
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

    function labelColor(button: FloatingActionButton): color {
        return (button.labelItem as Text).color;
    }

    function iconColor(button: FloatingActionButton): color {
        return (button.iconItem as Icon).color;
    }

    // The same size on every platform: neither density nor tap target change it
    // (floating_action_button.dart:708-729, generated/fab_defaults_m3.g.dart:21, 65, 69-70)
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
        const stage = createStage(data.platform, false);
        const button = createButton(stage, "add", {});
        // 16 + 24 + 8 + 34.618 + 20
        fuzzyCompare(button.width, 102.618, textTolerance);
        compare(button.height, 56);
        compare(button.leftPadding, 16);
        compare(button.rightPadding, 20);
        compareBox(box(button, button.background), 0, 0, 102.618, 56, "container");
        compareBox(box(button, button.iconItem), 16, 16, 24, 24, "icon");
        compareBox(box(button, button.labelItem), 48, 18, 34.618, 20, "label");
        compare(containerOf(button).radius, 16);
        // labelLarge (generated/typography_defaults_m3.g.dart:102-107)
        const label = button.labelItem as Text;
        compare(label.font.pixelSize, 14);
        compare(label.font.weight, Font.Medium);
        compare(label.fontInfo.family, "Roboto");

        // the label alone: 20 + 34.618 + 20
        button.icon.name = "";
        compare(button.iconItem, null);
        fuzzyCompare(button.width, 74.618, textTolerance);
        compare(button.height, 56);
        compare(button.leftPadding, 20);
        compareBox(box(button, button.labelItem), 20, 18, 34.618, 20, "label alone");
    }

    // The tap target is 48 wide where the theme pads it, and the container in its middle
    // (button.dart:420-437, 539-545); the height is above 48 anyway
    function test_narrowContainer() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "", {
            "text": "I"
        });
        const own = 40 + button.labelItem.width;
        verify(own < 48);
        compare(button.width, 48);
        compareBox(box(button, button.background), (48 - own) / 2, 0, own, 56, "container");
        // a width of its own is the container's
        button.width = 60;
        compareBox(box(button, button.background), 0, 0, 60, 56, "container with a width");
        button.width = undefined;
        stage.Theme.platform = Theme.MacOS;
        fuzzyCompare(button.width, own, 0.001);
        compareBox(box(button, button.background), 0, 0, own, 56, "container that is not padded");
    }

    // The content is laid out without a limit and stands in the middle, so in a button that is
    // too narrow it stands out on both sides, and in a wide one it is centered
    // (floating_action_button.dart:691-705, 934-989)
    function test_longLabel_data(): list<var> {
        return [
            {
                "tag": "left to right",
                "mirrored": false
            },
            {
                "tag": "right to left",
                "mirrored": true
            }
        ];
    }

    function test_longLabel(data) {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "add", {
            "text": "A label that is longer than the room there is for it"
        });
        button.LayoutMirroring.enabled = data.mirrored;
        const label = button.labelItem as Text;
        const natural = button.implicitWidth;
        fuzzyCompare(natural, 68 + label.implicitWidth, 0.001);
        verify(natural > 300);
        compare(button.width, natural);
        compare(label.lineCount, 1);

        for (const width of [200, natural + 100]) {
            button.width = width;
            compare(button.implicitWidth, natural);
            compare(button.height, 56);
            compare(label.lineCount, 1);
            verify(!label.truncated);
            fuzzyCompare(label.width, label.implicitWidth, 0.001);
            compareBox(box(button, button.background), 0, 0, width, 56, "container");
            const start = (width - natural) / 2;
            const labelX = data.mirrored ? start + 20 : start + 48;
            const iconX = data.mirrored ? start + natural - 40 : start + 16;
            compareBox(box(button, label), labelX, 18, label.implicitWidth, 20, "label in " + width);
            compareBox(box(button, button.iconItem), iconX, 16, 24, 24, "icon in " + width);
        }
    }

    // The height is the source's tight constraint, also for a label of more lines than fit
    function test_heightOfALabelWithLines() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "", {
            "text": "One\nTwo\nThree"
        });
        compare(button.height, 56);
        compare((button.labelItem as Text).lineCount, 3);
        compare(box(button, button.labelItem).y, -2);
    }

    // extendedPadding is directional (generated/fab_defaults_m3.g.dart:69-70)
    function test_mirrored() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "add", {});
        button.LayoutMirroring.enabled = true;
        compare(button.leftPadding, 20);
        compare(button.rightPadding, 16);
        compareBox(box(button, button.iconItem), 62.618, 16, 24, 24, "icon");
        compareBox(box(button, button.labelItem), 20, 18, 34.618, 20, "label");
        button.icon.name = "";
        compare(button.leftPadding, 20);
        compare(button.rightPadding, 20);
    }

    function test_colors_data(): list<var> {
        return [
            {
                "tag": "light",
                "dark": false,
                "highlight": "#66bcbcbc"
            },
            {
                "tag": "dark",
                "dark": true,
                "highlight": "#40cccccc"
            }
        ];
    }

    function compareColors(button: FloatingActionButton, data: var) {
        const scheme = button.Theme.colorScheme;
        const container = containerOf(button);
        compare(button.foregroundColor, scheme.onPrimaryContainer);
        compare(button.backgroundColor, scheme.primaryContainer);
        compare(container.color, scheme.primaryContainer);
        compare(iconColor(button), scheme.onPrimaryContainer);
        tryVerify(() => Qt.colorEqual(labelColor(button), scheme.onPrimaryContainer));
        // generated/fab_defaults_m3.g.dart:38-42
        compare(container.overlayColor, scheme.onPrimaryContainer);
        compare(container.hoverOpacity, 0.08);
        compare(container.focusOpacity, 0.1);
        // theme_data.dart:597, ink_well.dart:1076
        compare(container.pressedOverlayColor, Qt.color(data.highlight));
        compare(container.pressedOpacity, 1);
        fuzzyCompare(container.rippleColor.a, 0.1, 0.002);
        verify(Qt.colorEqual(Qt.alpha(container.rippleColor, 1), scheme.onPrimaryContainer));
        // theme_data.dart:565
        compare(container.shadowColor, Qt.color("#000000"));
    }

    function test_colors(data) {
        const stage = createStage(Theme.IOS, data.dark);
        const button = createButton(stage, "add", {});
        compareColors(button, data);
        const before = Qt.color(button.backgroundColor);

        // the theme changes under it
        const other = test_colors_data()[data.dark ? 0 : 1];
        stage.Theme.brightness = other.dark ? Theme.Dark : Theme.Light;
        verify(!Qt.colorEqual(button.backgroundColor, before));
        compareColors(button, other);
        stage.Theme.colorSchemeSeed = "#006400";
        verify(!Qt.colorEqual(button.Theme.colorScheme.primaryContainer, before));
        compareColors(button, other);
    }

    // The colors of an app hold for the label, the icon and the fill, and not for the states
    // (floating_action_button.dart:627-640)
    function test_ownColors() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "add", {
            "foregroundColor": "#ffffff",
            "backgroundColor": "#006400"
        });
        compare(labelColor(button), Qt.color("#ffffff"));
        compare(iconColor(button), Qt.color("#ffffff"));
        compare(containerOf(button).color, Qt.color("#006400"));
        compare(containerOf(button).overlayColor, stage.Theme.colorScheme.onPrimaryContainer);
        verify(Qt.colorEqual(Qt.alpha(containerOf(button).rippleColor, 1), stage.Theme.colorScheme.onPrimaryContainer));
    }

    // There is no disabled look (floating_action_button.dart:55-59, 647-651)
    function test_disabled() {
        const stage = createStage(Theme.MacOS, false);
        const button = createButton(stage, "add", {
            "x": 20,
            "y": 20
        });
        clicks.target = button;
        const container = containerOf(button);
        button.enabled = false;
        wait(250);
        const scheme = stage.Theme.colorScheme;
        compare(labelColor(button), scheme.onPrimaryContainer);
        compare(iconColor(button), scheme.onPrimaryContainer);
        compare(container.color, scheme.primaryContainer);
        compare(container.animatedElevation, 6);
        // nothing to hover, to click or to press
        mouseMove(button, 30, 28);
        mouseClick(button, 30, 28);
        const touch = touchEvent(button);
        touch.press(0, button, 30, 28).commit();
        touch.release(0, button, 30, 28).commit();
        verify(!container.hovered);
        compare(container.elevation, 6);
        compare(container.ink, null);
        compare(clicks.count, 0);
    }

    function test_mouse() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "add", {
            "x": 20,
            "y": 20
        });
        const container = containerOf(button);
        clicks.target = button;
        mouseMove(stage, 300, 250);
        verify(!container.hovered);
        mouseMove(button, 30, 28);
        tryCompare(container, "hovered", true);
        mousePress(button, 30, 28);
        skipIfActivationLost();
        verify(button.down);
        mouseRelease(button, 30, 28);
        compare(clicks.count, 1);
        mouseMove(stage, 300, 250);
        tryCompare(container, "hovered", false);
    }

    // A finger is no hover, and its press is at rest's elevation
    function test_finger() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "add", {
            "x": 20,
            "y": 20
        });
        const container = containerOf(button);
        clicks.target = button;
        const touch = touchEvent(button);
        touch.press(0, button, 30, 28).commit();
        skipIfActivationLost();
        verify(button.down);
        verify(!container.hovered);
        compare(container.elevation, 6);
        touch.release(0, button, 30, 28).commit();
        compare(clicks.count, 1);
        verify(!button.activeFocus);
    }

    function test_keyboard() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "add", {});
        clicks.target = button;
        compare(button.focusPolicy, Qt.TabFocus);
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.visualFocus);
        keyClick(Qt.Key_Space);
        compare(clicks.count, 1);
        keyClick(Qt.Key_Return);
        compare(clicks.count, 2);
        keyClick(Qt.Key_Enter);
        compare(clicks.count, 3);
        button.enabled = false;
        keyClick(Qt.Key_Return);
        compare(clicks.count, 3);
    }

    // tooltip (floating_action_button.dart:543-545)
    function test_tooltip() {
        const stage = createStage(Theme.IOS, false);
        const button = createButton(stage, "add", {
            "x": 20,
            "y": 100,
            "tooltip": "Creates one more"
        });
        let holder = null;
        for (let i = 0; i < button.data.length; ++i) {
            if (button.data[i] instanceof AttachedTooltip)
                holder = button.data[i] as AttachedTooltip;
        }
        verify(holder);
        compare(holder.tooltip, null);
        mouseMove(button, 30, 28);
        verify(holder.tooltip);
        compare(holder.tooltip.message, "Creates one more");
        tryCompare(holder.tooltip, "opened", true);
        mouseMove(stage, 300, 10);
        tryCompare(holder.tooltip, "visible", false);
    }

    // The example of the file's header, the source's endFloat: 16 from the edges, above the
    // window's inset at the bottom, above a fixed bar, whose height counts the inset
    // (floating_action_button_location.dart:523-533, 565-587)
    function test_placeOfTheExample() {
        const page = createTemporaryObject(pageComponent, testCase.parent) as ExamplePage;
        const button = page.button;
        compare(page.snackBar.height, 0);
        compare(button.x + button.width, page.width - 16);
        compare(button.y + button.height, page.height - 16);
        page.SafeArea.additionalMargins.bottom = 34;
        page.SafeArea.additionalMargins.right = 20;
        compare(button.x + button.width, page.width - 36);
        compare(button.y + button.height, page.height - 50);

        page.snackBar.open();
        tryCompare(page.snackBar, "opened", true);
        verify(page.snackBar.height > 34);
        compare(button.y + button.height, page.height - page.snackBar.height - 16);
        page.snackBar.close();
        tryCompare(page.snackBar, "visible", false);
        compare(button.y + button.height, page.height - 50);
    }

    component ExamplePage: Item {
        readonly property alias button: pageButton
        readonly property alias snackBar: bar

        width: 360
        height: 280

        FloatingActionButton {
            id: pageButton

            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: 16 + parent.SafeArea.margins.right
            anchors.bottomMargin: 16 + Math.max(parent.SafeArea.margins.bottom, bar.height)
            icon.name: "add"
            text: "Create"
        }

        SnackBar {
            id: bar

            content: "Created"
        }
    }

    name: "FloatingActionButton"
    when: windowShown
    width: 400
    height: 300

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Regular.ttf")
    }

    FontLoader {
        source: Qt.resolvedUrl("../../../tools/golden/fonts/Roboto-Medium.ttf")
    }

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
            text: "Label"
        }
    }

    Component {
        id: pageComponent

        ExamplePage {}
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
