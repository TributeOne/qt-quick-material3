// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// SwitchListTile: its rectangles against the reference
// (tools/golden/reference/list_tile/switch.*.json), that it toggles, the switch of a
// disabled tile, and what it shares with ListTile, whose tests cover the layout and the
// states (tst_listtile.qml).
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. The state is watched from the start of each test; a
    // test that presses calls skipIfActivationLost() after the press, before what it
    // asserts about it. Offscreen the application stays active.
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
        return stage;
    }

    function rectOf(item: Item, stage: Item): rect {
        const at = item.mapToItem(stage, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function compareRect(actual: rect, expected: var, what: string) {
        compare(actual.x, expected[0], what + " x");
        compare(actual.y, expected[1], what + " y");
        compare(actual.width, expected[2], what + " width");
        compare(actual.height, expected[3], what + " height");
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

    function test_defaults() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        compare(tile.title, "");
        compare(tile.subtitle, "");
        compare(tile.secondary, null);
        verify(!tile.checked);
        verify(tile.checkable);
        verify(!tile.isThreeLine);
        verify(!tile.dense);
        verify(!tile.selected);
        compare(tile.horizontalTitleGap, 16);
        compare(tile.minVerticalPadding, 8);
        compare(tile.minLeadingWidth, 24);
        compare(tile.minTileHeight, 56);
        compare(tile.leftPadding, 16);
        compare(tile.rightPadding, 24);
        compare(tile.tileColor.a, 0);
        compare(tile.selectedTileColor.a, 0);
        compare(tile.titleItem, null);
        compare(tile.leadingItem, null);
        verify(tile.trailingItem);
        compare(tile.trailingItem, tile.indicator);
    }

    // Rectangles are [x, y, width, height] in a scene of 360 by 88 with the tile over the
    // full width, centered vertically; off is the state enabled, on the state selected
    function test_reference_data(): var {
        return [
            {
                // switch.enabled.ios.light.json
                tag: "off ios",
                platform: Theme.IOS,
                checked: false,
                container: [0, 16, 360, 56],
                title: [16, 32, 244, 24],
                trailing: [276, 24, 60, 40]
            },
            {
                // switch.selected.ios.light.json
                tag: "on ios",
                platform: Theme.IOS,
                checked: true,
                container: [0, 16, 360, 56],
                title: [16, 32, 244, 24],
                trailing: [276, 24, 60, 40]
            },
            {
                // switch.enabled.macos.light.json
                tag: "off macos",
                platform: Theme.MacOS,
                checked: false,
                container: [0, 20, 360, 48],
                title: [16, 32, 248, 24],
                trailing: [276, 24, 60, 40]
            },
            {
                // switch.selected.macos.light.json
                tag: "on macos",
                platform: Theme.MacOS,
                checked: true,
                container: [0, 20, 360, 48],
                title: [16, 32, 248, 24],
                trailing: [276, 24, 60, 40]
            }
        ];
    }

    function test_reference(data: var) {
        const stage = createStage(data.platform);
        const tile = stage.tile;
        tile.title = "Title";
        tile.checked = data.checked;
        compareRect(rectOf(tile.background, stage), data.container, "container");
        compareRect(rectOf(tile, stage), data.container, "tile");
        compareRect(rectOf(tile.titleItem, stage), data.title, "title");
        compareRect(rectOf(tile.trailingItem, stage), data.trailing, "trailing");
    }

    // The switch in the tile: the track and the thumb of the Switch (tst_switch.qml), in
    // the box of the tap target size shrinkWrap on every platform
    // (switch_list_tile.dart:621)
    function test_switchInTheTile() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        const box = tile.trailingItem as SwitchIndicator;
        verify(box);
        verify(!box.padded);
        verify(!box.checked);
        compare((box.trackItem as Rectangle).color, scheme.surfaceContainerHighest);
        compare((box.thumbItem as Rectangle).color, scheme.outline);
        compare(box.thumbItem.width, 16);
        tile.checked = true;
        verify(box.checked);
        compare((box.trackItem as Rectangle).color, scheme.primary);
        compare((box.thumbItem as Rectangle).color, scheme.onPrimary);
        compare(box.thumbItem.width, 24);
    }

    // A disabled tile disables its switch (switch_list_tile.dart:614-616, 668): the
    // disabled colors of generated/switch_defaults_m3.g.dart:19-24, 53-58, 87-92, in both
    // themes, the thumb blended over the surface (switch.dart:1645-1648)
    function test_disabledSwitch_data(): var {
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

    function test_disabledSwitch(data: var) {
        const stage = createStage(Theme.IOS);
        stage.Theme.brightness = data.brightness;
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        tile.title = "Title";
        const box = tile.trailingItem as SwitchIndicator;
        const track = box.trackItem as Rectangle;
        const outline = box.outlineItem as Rectangle;
        const thumb = box.thumbItem as Rectangle;
        const alpha = (color, opacity) => Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
        const over = (a, b) => Qt.rgba(a.r * a.a + b.r * (1 - a.a), a.g * a.a + b.g * (1 - a.a), a.b * a.a + b.b * (1 - a.a), 1);
        const same = (a, b) => Math.abs(a.r - b.r) < 0.01 && Math.abs(a.g - b.g) < 0.01 && Math.abs(a.b - b.b) < 0.01 && Math.abs(a.a - b.a) < 0.01;

        tile.enabled = false;
        verify(!box.enabled);
        verify(same(track.color, alpha(scheme.surfaceContainerHighest, 0.12)), "track, off");
        verify(same(outline.border.color, alpha(scheme.onSurface, 0.12)), "outline, off");
        verify(same(thumb.color, over(alpha(scheme.onSurface, 0.38), scheme.surface)), "thumb, off");
        tile.checked = true;
        verify(same(track.color, alpha(scheme.onSurface, 0.12)), "track, on");
        verify(!outline.visible);
        compare(thumb.color, scheme.surface);
        tile.enabled = true;
        compare(track.color, scheme.primary);
        compare(thumb.color, scheme.onPrimary);
    }

    function test_secondary() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        const icon = createTemporaryObject(iconComponent, stage) as Icon;
        tile.secondary = icon;
        compare(tile.leadingItem, icon);
        compareRect(rectOf(icon, stage), [16, 32, 24, 24], "secondary");
        compare(rectOf(tile.titleItem, stage).x, 56);
        compare(tile.titleItem.width, 320 - 40 - 76);
        compare(icon.color, stage.Theme.colorScheme.onSurfaceVariant);
    }

    // switch_list_tile.dart:653-660: the texts and icons of a selected tile have the color
    // scheme's secondary
    function test_selected() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        const icon = createTemporaryObject(iconComponent, stage) as Icon;
        tile.secondary = icon;
        compare((tile.titleItem as Text).color, scheme.onSurface);
        compare((tile.subtitleItem as Text).color, scheme.onSurfaceVariant);
        tile.selected = true;
        compare((tile.titleItem as Text).color, scheme.secondary);
        compare((tile.subtitleItem as Text).color, scheme.secondary);
        compare(icon.color, scheme.secondary);
        compare((tile.background as ListTileBackground).color.a, 0);
        tile.selectedTileColor = "#00ff00";
        compare((tile.background as ListTileBackground).color, "#00ff00");
        // selected says nothing about the switch
        verify(!tile.checked);
    }

    // ListTile's titleElide, subtitleElide, titleMaximumLineCount and
    // subtitleMaximumLineCount (tst_listtile.qml has the rest)
    function test_elide() {
        const stage = createStage(Theme.IOS);
        stage.height = 200;
        stage.width = 160;
        const tile = stage.tile;
        tile.title = "A title that is much too long for a tile this narrow";
        tile.subtitle = "A subtitle that is much too long for a tile this narrow";
        tile.isThreeLine = true;
        const titleText = tile.titleItem as Text;
        const subtitleText = tile.subtitleItem as Text;
        compare(tile.titleElide, Text.ElideNone);
        compare(tile.subtitleElide, Text.ElideNone);
        compare(tile.subtitleMaximumLineCount, 2147483647);
        verify(titleText.lineCount >= 2);
        verify(subtitleText.lineCount > 2);
        tile.titleElide = Text.ElideRight;
        tile.subtitleElide = Text.ElideRight;
        tile.subtitleMaximumLineCount = 2;
        compare(titleText.lineCount, 1);
        verify(titleText.truncated);
        compare(subtitleText.lineCount, 2);
        verify(subtitleText.truncated);
        compare(tile.height, 88); // list_tile.dart:1503
        compare(tile.titleMaximumLineCount, 2147483647);
        tile.titleMaximumLineCount = 2;
        compare(titleText.lineCount, 2);
        verify(titleText.truncated);
        // stacked between the paddings (list_tile.dart:1647-1662)
        compare(tile.height, 8 + 48 + 40 + 8);
    }

    // ListTile's titleContent and subtitleContent (tst_listtile.qml has the rest): a row of
    // buttons as the subtitle makes a tile of two lines, 72 high (list_tile.dart:1504),
    // as wide as the room beside the switch
    function test_content() {
        const stage = createStage(Theme.IOS);
        stage.height = 120;
        const tile = stage.tile;
        tile.title = "Title";
        const row = createTemporaryObject(buttonRowComponent, stage) as Row;
        verify(row);
        tile.subtitleContent = row;
        compare(tile.subtitleItem, row);
        compare(row.parent, tile.contentItem);
        compare(tile.height, 72);
        compare(row.width, 320 - 76);
        compare(rectOf(row, stage).x, 16);
        const box = createTemporaryObject(boxComponent, stage) as Rectangle;
        tile.titleContent = box;
        compare(tile.titleItem, box);
        compare(box.width, 320 - 76);
        compare(tile.Accessible.name, "Title");
        tile.titleContent = null;
        tile.subtitleContent = null;
        compare(tile.subtitleItem, null);
        compare(tile.height, 56);
    }

    function test_mirrored() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(tile.mirrored);
        compare(rectOf(tile.trailingItem, stage).x, 24);
        compare(rectOf(tile.titleItem, stage).x, 24 + 76);
        const box = tile.trailingItem as SwitchIndicator;
        verify(box.mirrored);
        // the thumb of a switch that is off is at the right
        verify(box.thumbItem.x > box.width / 2);
    }

    function test_tapToggles() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        toggledSpy.target = tile;
        toggledSpy.clear();
        clickSpy.target = tile;
        clickSpy.clear();

        // anywhere on the tile
        mouseClick(tile, 40, 28);
        testCase.skipIfActivationLost();
        verify(tile.checked);
        compare(toggledSpy.count, 1);
        compare(clickSpy.count, 1);
        // and on the switch
        mouseClick(tile, 306, 28);
        testCase.skipIfActivationLost();
        verify(!tile.checked);
        compare(toggledSpy.count, 2);

        // setting it is no toggling by the user
        tile.checked = true;
        compare(toggledSpy.count, 2);

        tile.enabled = false;
        mouseClick(tile, 40, 28);
        verify(tile.checked);
        compare(toggledSpy.count, 2);
    }

    function test_keyboard() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        verify(tile.activeFocusOnTab);
        stage.before.forceActiveFocus();
        testCase.tabTo(tile);
        verify(tile.activeFocus);
        verify(tile.visualFocus);

        toggledSpy.target = tile;
        toggledSpy.clear();
        keyClick(Qt.Key_Space);
        verify(tile.checked);
        compare(toggledSpy.count, 1);
        keyClick(Qt.Key_Return);
        verify(!tile.checked);
        compare(toggledSpy.count, 2);
        keyClick(Qt.Key_Enter);
        verify(tile.checked);
        compare(toggledSpy.count, 3);
    }

    function test_accessibility() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        compare(tile.Accessible.role, Accessible.ListItem);
        compare(tile.Accessible.name, "Title");
        compare(tile.Accessible.description, "Supporting text");
        verify(tile.Accessible.checkable);
        verify(!tile.Accessible.checked);
        tile.checked = true;
        verify(tile.Accessible.checked);
        verify(!tile.Accessible.selected);
        tile.selected = true;
        verify(tile.Accessible.selected);
    }

    name: "SwitchListTile"
    when: windowShown
    width: 400
    height: 240

    component Stage: FocusScope {
        id: stage

        property alias tile: tile
        property alias before: before

        width: 360
        height: 88

        Item {
            id: before

            activeFocusOnTab: true
        }

        SwitchListTile {
            id: tile

            anchors.alignWhenCentered: false
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: iconComponent

        Icon {
            name: "bookmark_border"
        }
    }

    Component {
        id: buttonRowComponent

        Row {
            spacing: 8
            // the baseline of a label in buttons 20 high
            baselineOffset: 15

            T.Button {
                implicitWidth: 60
                implicitHeight: 20
            }

            T.Button {
                implicitWidth: 60
                implicitHeight: 20
            }
        }
    }

    Component {
        id: boxComponent

        Rectangle {
            width: 40
            height: 24
            color: "#008000"
        }
    }

    SignalSpy {
        id: toggledSpy

        signalName: "toggled"
    }

    SignalSpy {
        id: clickSpy

        signalName: "clicked"
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
