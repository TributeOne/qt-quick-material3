// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Templates as T
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's ItemDelegate: a one-line ListTile with the template's text and icon. Its
// sizes by platform, its paddings and their mirror, its colors by state in both themes
// (those of ListTile, list_tile.dart, generated/list_tile_defaults_m3.g.dart), the
// container of ListTile with its states, that an app's own contentItem replaces the
// default one, and what it does with the mouse, a touch and the keyboard. Its role, name
// and selected state as assistive technology sees them: tst_accessible.cpp.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile; a test that presses calls skipIfActivationLost() after the press.
    // Offscreen the application stays active.
    property bool activationLost: false

    // What the tile's ink shows of a state (hovered, focused, pressed, pressX, pressY); false while
    // there is no ink, which comes with the first state
    function shown(tile: T.AbstractButton, state: string): var {
        const ink = (tile.background as ListTileSurface).ink as ListTileBackground;
        return ink === null ? false : ink[state];
    }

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
        return stage;
    }

    // The rectangle of an item in the delegate's coordinates
    function rectOf(item: Item, control: Item): rect {
        const at = item.mapToItem(control, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function compareRect(actual: rect, expected: var, what: string) {
        compare(actual.x, expected[0], what + " x");
        compare(actual.y, expected[1], what + " y");
        compare(actual.width, expected[2], what + " width");
        compare(actual.height, expected[3], what + " height");
    }

    function centerPixel(item: Item): color {
        const image = grabImage(item);
        return Pixels.center(image);
    }

    function near(actual: color, r: int, g: int, b: int): bool {
        return Math.abs(actual.r * 255 - r) <= 1.5 && Math.abs(actual.g * 255 - g) <= 1.5 && Math.abs(actual.b * 255 - b) <= 1.5;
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

    // Puts the mouse pointer of the test into the stage beside the delegate
    function parkPointer(stage: Item) {
        mouseMove(stage, stage.width - 2, stage.height - 2);
    }

    // A one-line ListTile: 56 high, 48 at the desktop's density -2 (list_tile.dart:1499-
    // 1507, theme_data.dart:3347); the paddings 16 at the start and 24 at the end, none above
    // and below (generated/list_tile_defaults_m3.g.dart:13)
    function test_size_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 56
            },
            {
                tag: "android",
                platform: Theme.Android,
                height: 56
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 48
            },
            {
                tag: "linux",
                platform: Theme.Linux,
                height: 48
            }
        ];
    }

    function test_size(data: var) {
        const stage = createStage(data.platform);
        const control = stage.control;
        compare(control.implicitHeight, data.height);
        compare(control.height, data.height);
        compare(control.width, 360);
        compare(control.leftPadding, 16);
        compare(control.rightPadding, 24);
        compare(control.topPadding, 0);
        compare(control.bottomPadding, 0);
        compare(control.focusPolicy, Qt.TabFocus);
        compare(control.background.width, 360);
        compare(control.background.height, data.height);
        // without text there is no line, and the delegate is as high
        compare(control.labelItem, null);
        compare(control.iconItem, null);
        control.text = "Item";
        compare(control.height, data.height);
        verify(control.labelItem);
        compare(control.iconItem, null);
    }

    // The line of the text: bodyLarge, 24 high, in the middle of the height, from the start
    // padding to the end padding (the room of a ListTile's title, list_tile.dart:1569-1598);
    // with an icon, the icon at the start padding and the text after the least leading width
    // 24 and the gap 16, which the density makes 12 on the desktop (list_tile.dart:1413,
    // generated/list_tile_defaults_m3.g.dart:14)
    function test_layout_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 56,
                gap: 16
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 48,
                gap: 12
            }
        ];
    }

    function test_layout(data: var) {
        const stage = createStage(data.platform);
        const control = stage.control;
        control.text = "Item";
        const line = (data.height - 24) / 2;
        compareRect(rectOf(control.labelItem, control), [16, line, 360 - 16 - 24, 24], "label");
        compare((control.labelItem as Text).text, "Item");
        compare((control.labelItem as Text).font, stage.Theme.textTheme.bodyLarge.font);

        control.icon.name = "bookmark_border";
        verify(control.iconItem as Icon);
        compare((control.iconItem as Icon).name, "bookmark_border");
        compareRect(rectOf(control.iconItem, control), [16, (data.height - 24) / 2, 24, 24], "icon");
        const textX = 16 + 24 + data.gap;
        compareRect(rectOf(control.labelItem, control), [textX, line, 360 - 24 - textX, 24], "label beside the icon");

        control.icon.name = "";
        compare(control.iconItem, null);
        compare(rectOf(control.labelItem, control).x, 16);
    }

    // In a mirrored layout the paddings and the places change sides
    function test_mirrored() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(control.mirrored);
        compare(control.leftPadding, 24);
        compare(control.rightPadding, 16);
        control.text = "Item";
        control.icon.name = "bookmark_border";
        compareRect(rectOf(control.iconItem, control), [360 - 16 - 24, 16, 24, 24], "icon");
        compareRect(rectOf(control.labelItem, control), [24, 16, 360 - 24 - 56, 24], "label");
        compare((control.labelItem as Text).effectiveHorizontalAlignment, Text.AlignRight);
    }

    function test_colors_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                disabled: "#61000000" // Colors.black38, theme_data.dart:594
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                disabled: "#62ffffff" // Colors.white38, theme_data.dart:594
            }
        ];
    }

    function test_colors(data: var) {
        const stage = createStage(Theme.IOS);
        stage.Theme.brightness = data.brightness;
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        control.text = "Item";
        control.icon.name = "bookmark_border";
        const label = control.labelItem as Text;
        const icon = control.iconItem as Icon;
        const container = control.background as ListTileSurface;
        verify(container);

        // enabled: generated/list_tile_defaults_m3.g.dart:28, 42, 25
        compare(label.color, scheme.onSurface);
        compare(icon.color, scheme.onSurfaceVariant);
        compare(container.color.a, 0);

        // highlighted is a selected tile: the text and the icon in selectedColor, no fill
        // (generated/list_tile_defaults_m3.g.dart:39, list_tile.dart:836)
        control.highlighted = true;
        compare(label.color, scheme.primary);
        compare(icon.color, scheme.primary);
        compare(container.color.a, 0);
        control.highlighted = false;
        compare(label.color, scheme.onSurface);

        // disabled: the theme's disabled color, also when highlighted
        // (list_tile.dart:856-895)
        control.enabled = false;
        compare(label.color, data.disabled);
        compare(icon.color, data.disabled);
        control.highlighted = true;
        compare(label.color, data.disabled);
        compare(icon.color, data.disabled);

        // the icon's color follows the delegate, as a ListTile's leading icon
        control.enabled = true;
        control.highlighted = false;
        control.icon.color = "#ff0000";
        compare(icon.color, scheme.onSurfaceVariant);
    }

    // The container is ListTile's, given the delegate's states: the hover of a mouse, the
    // focus from the keyboard, the press and where it happened
    function test_states() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        control.text = "Item";
        parkPointer(stage);
        verify(!testCase.shown(control, "hovered"));
        verify(!testCase.shown(control, "focused"));
        verify(!testCase.shown(control, "pressed"));

        stage.before.forceActiveFocus();
        testCase.tabTo(control);
        verify(control.visualFocus);
        verify(testCase.shown(control, "focused"));
        // a focus that is not from the keyboard is not shown
        stage.before.forceActiveFocus();
        control.forceActiveFocus(Qt.MouseFocusReason);
        verify(!testCase.shown(control, "focused"));
        stage.before.forceActiveFocus();

        mouseMove(control, 300, 28);
        verify(testCase.shown(control, "hovered"));
        mousePress(control, 120, 20);
        testCase.skipIfActivationLost();
        verify(control.down);
        verify(testCase.shown(control, "pressed"));
        compare(testCase.shown(control, "pressX"), 120);
        compare(testCase.shown(control, "pressY"), 20);
        mouseRelease(control, 120, 20);
        testCase.skipIfActivationLost();
        verify(!testCase.shown(control, "pressed"));
        parkPointer(stage);
        verify(!testCase.shown(control, "hovered"));
    }

    // The focused container in the light theme: the surface (254, 247, 255) under black at
    // 0.12 (theme_data.dart:561), as the reference shows a focused ListTile
    // (one_line.focused.ios.light.png). The state layer is drawn by a shader, which the
    // software renderer leaves out.
    function test_focusedPixels() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        control.text = "Item";
        if (stage.GraphicsInfo.api === GraphicsInfo.Software)
            skip("The pixels of the state layer need a window that draws shaders.");
        // the pointer of an earlier test may still rest on the row and hover it
        testCase.parkPointer(stage);
        tryVerify(() => !testCase.shown(control, "hovered"));
        stage.before.forceActiveFocus();
        testCase.tabTo(control);
        verify(control.visualFocus);
        tryVerify(() => testCase.near(testCase.centerPixel(stage), 223, 217, 224));
    }

    // A touch presses and clicks, but is no hover
    function test_touchDoesNotHover() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        control.text = "Item";
        parkPointer(stage);
        clickSpy.target = control;
        clickSpy.clear();
        const touch = touchEvent(control);
        touch.press(0, control, 100, 28).commit();
        testCase.skipIfActivationLost();
        verify(testCase.shown(control, "pressed"));
        verify(!testCase.shown(control, "hovered"));
        touch.release(0, control, 100, 28).commit();
        testCase.skipIfActivationLost();
        verify(!testCase.shown(control, "hovered"));
        compare(clickSpy.count, 1);
    }

    function test_click() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        control.text = "Item";
        clickSpy.target = control;
        clickSpy.clear();
        mouseClick(control);
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
        holdSpy.target = control;
        verify(holdSpy.valid);

        // checkable and checked are the template's
        control.checkable = true;
        mouseClick(control);
        testCase.skipIfActivationLost();
        verify(control.checked);

        // a disabled delegate takes no click and shows no hover
        control.enabled = false;
        mouseMove(control, 300, 28);
        verify(!testCase.shown(control, "hovered"));
        mouseClick(control);
        compare(clickSpy.count, 2);
    }

    function test_keyboard() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        control.text = "Item";
        verify(control.activeFocusOnTab);
        stage.before.forceActiveFocus();
        testCase.tabTo(control);
        verify(control.activeFocus);

        clickSpy.target = control;
        clickSpy.clear();
        keyClick(Qt.Key_Space);
        compare(clickSpy.count, 1);
        keyClick(Qt.Key_Return);
        compare(clickSpy.count, 2);
        keyClick(Qt.Key_Enter);
        compare(clickSpy.count, 3);

        stage.before.forceActiveFocus();
        control.enabled = false;
        keyClick(Qt.Key_Tab);
        verify(!control.activeFocus);
    }

    // interactive false: the row of a ListTile without onTap and onLongPress, whose InkWell
    // takes nothing (list_tile.dart:989-990) while the row stays enabled
    function test_interactive() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        control.text = "Item";
        control.icon.name = "inbox";
        control.checkable = true;
        verify(control.interactive);
        control.interactive = false;
        verify(control.enabled);
        verify(!(control.background as ListTileSurface).interactive);
        clickSpy.target = control;
        clickSpy.clear();
        parkPointer(stage);

        // the colors of an enabled row (generated/list_tile_defaults_m3.g.dart:28, 42)
        compare((control.labelItem as Text).color, scheme.onSurface);
        compare((control.iconItem as Icon).color, scheme.onSurfaceVariant);

        // no hover, no press, no click and no toggle by the mouse or a touch
        mouseMove(control, 300, 28);
        verify(!testCase.shown(control, "hovered"));
        mousePress(control, 120, 20);
        verify(!control.down);
        verify(!testCase.shown(control, "pressed"));
        mouseRelease(control, 120, 20);
        const touch = touchEvent(control);
        touch.press(0, control, 100, 28).commit();
        verify(!testCase.shown(control, "pressed"));
        touch.release(0, control, 100, 28).commit();
        compare(clickSpy.count, 0);
        verify(!control.checked);

        // Tab passes it by (checked in the chain: where macOS keeps Tab to text fields and
        // lists, a pressed Tab says nothing), and keys given to it anyway do nothing
        compare(control.focusPolicy, Qt.NoFocus);
        verify(!control.activeFocusOnTab);
        verify(stage.before.nextItemInFocusChain(true) !== control);
        control.forceActiveFocus(Qt.TabFocusReason);
        verify(!testCase.shown(control, "focused"));
        keyClick(Qt.Key_Space);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        compare(clickSpy.count, 0);
        verify(!control.checked);
        compare(control.Accessible.role, Accessible.ListItem);

        // back
        stage.before.forceActiveFocus();
        control.interactive = true;
        verify((control.background as ListTileSurface).interactive);
        verify(control.activeFocusOnTab);
        // the chain follows the system's setting too: where Tab reaches only text fields
        // and lists (macOS without full keyboard access) it skips every tile
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            compare(stage.before.nextItemInFocusChain(true), control);
        testCase.tabTo(control);
        verify(testCase.shown(control, "focused"));
        keyClick(Qt.Key_Return);
        compare(clickSpy.count, 1);
        verify(control.checked);
        mouseMove(control, 300, 28);
        verify(testCase.shown(control, "hovered"));
        mouseClick(control, 120, 20);
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 2);
        verify(!control.checked);
    }

    // interactive false with an app's own contentItem: the delegate takes no press, the
    // button in the content keeps its own
    function test_interactiveOwnContent() {
        const stage = createTemporaryObject(ownButtonComponent, testCase.parent) as OwnButtonStage;
        verify(stage);
        const control = stage.control;
        control.interactive = false;
        clickSpy.target = control;
        clickSpy.clear();
        mouseClick(control, 40, 20);
        compare(clickSpy.count, 0);
        verify(!testCase.shown(control, "pressed"));
        const buttonSpy = createTemporaryObject(spyComponent, testCase, {
            target: stage.button
        }) as SignalSpy;
        mouseClick(stage.button);
        compare(buttonSpy.count, 1);
        compare(clickSpy.count, 0);
        control.interactive = true;
        mouseClick(control, 40, 20);
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
    }

    // An app's own contentItem replaces the default one, gets the room inside the
    // paddings, and the delegate keeps its least height
    function test_ownContentItem() {
        const stage = createTemporaryObject(ownContentComponent, testCase.parent) as OwnContentStage;
        verify(stage);
        stage.Theme.platform = Theme.IOS;
        const control = stage.control;
        compare(control.contentItem, stage.row);
        compare(control.labelItem, null);
        compare(control.iconItem, null);
        compare(control.height, 56);
        compareRect(rectOf(stage.row, control), [16, 0, 360 - 16 - 24, 56], "content");
        verify(control.background as ListTileSurface);
        // a higher content makes a higher delegate
        stage.row.implicitHeight = 72;
        compare(control.height, 72);
        // the colors are the app's; it reads highlighted itself
        control.highlighted = true;
        compare(stage.row.color, stage.Theme.colorScheme.primary);
    }

    function test_accessibility() {
        const stage = createStage(Theme.IOS);
        const control = stage.control;
        control.text = "Item";
        compare(control.Accessible.role, Accessible.ListItem);
        compare(control.Accessible.name, "Item");
        verify(control.Accessible.selectable);
        verify(!control.Accessible.selected);
        control.highlighted = true;
        verify(control.Accessible.selected);
        // the line is not an element of its own
        verify(control.labelItem.Accessible.ignored);
    }

    name: "ItemDelegate"
    when: windowShown
    width: 400
    height: 200

    component Stage: FocusScope {
        id: stage

        property alias control: control
        property alias before: before

        width: 360
        height: 100

        Rectangle {
            anchors.fill: parent
            color: stage.Theme.colorScheme.surface
        }

        Item {
            id: before

            activeFocusOnTab: true
        }

        ItemDelegate {
            id: control

            anchors.left: parent.left
            anchors.right: parent.right
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    component OwnContentStage: Item {
        id: ownStage

        property alias control: control
        property alias row: row

        width: 360
        height: 100

        ItemDelegate {
            id: control

            anchors.left: parent.left
            anchors.right: parent.right

            contentItem: Rectangle {
                id: row

                implicitWidth: 100
                implicitHeight: 40
                color: control.highlighted ? ownStage.Theme.colorScheme.primary : "#808080"
            }
        }
    }

    Component {
        id: ownContentComponent

        OwnContentStage {}
    }

    component OwnButtonStage: Item {
        property alias control: control
        property alias button: button

        width: 360
        height: 100

        ItemDelegate {
            id: control

            anchors.left: parent.left
            anchors.right: parent.right

            contentItem: Item {
                id: ownContent

                implicitHeight: 48

                IconButton {
                    id: button

                    anchors.right: ownContent.right
                    text: "More"
                    icon.name: "more_vert"
                }
            }
        }
    }

    Component {
        id: ownButtonComponent

        OwnButtonStage {}
    }

    Component {
        id: spyComponent

        SignalSpy {
            signalName: "clicked"
        }
    }

    SignalSpy {
        id: clickSpy

        signalName: "clicked"
    }

    SignalSpy {
        id: holdSpy

        signalName: "pressAndHold"
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
