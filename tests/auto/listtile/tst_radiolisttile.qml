// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// RadioListTile: its rectangles with the radio button at the start, at the end and at the start
// without a content padding (the scenes radio/tile*, tools/golden/SCENES.md), the radio button
// in it, and what it shares with ListTile, whose tests cover the layout and the states
// (tst_listtile.qml). What choosing does, the keyboard of a group and the ink are in
// tests/auto/radio.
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

    function indicatorOf(tile: RadioListTile): RadioIndicator {
        const indicator = tile.indicator as RadioIndicator;
        verify(indicator);
        return indicator;
    }

    function test_defaults() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        compare(tile.title, "");
        compare(tile.subtitle, "");
        compare(tile.secondary, null);
        verify(!tile.checked);
        verify(tile.checkable);
        verify(tile.autoExclusive);
        compare(tile.controlAffinity, RadioListTile.Platform);
        verify(tile.radioLeading);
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
        compare(tile.leadingItem, tile.indicator);
        compare(tile.trailingItem, null);
        const indicator = indicatorOf(tile);
        // MaterialTapTargetSize.shrinkWrap on every platform (radio_list_tile.dart:693)
        verify(!indicator.padded);
        compare(indicator.width, 40);
        compare(indicator.height, 40);
    }

    // Rectangles are [x, y, width, height] in a scene of 360 by 88 with the tile over the
    // full width, centered vertically. The tile is 56 high on ios and 48 on macos
    // (list_tile.dart:1499-1506), the radio button 40 by 40 and, with the density of macos, 32
    // by 32 (radio.dart:713-723, radio_list_tile.dart:693) in the middle of the tile's height;
    // the content padding 16 at the start and 24 at the end
    // (generated/list_tile_defaults_m3.g.dart:13), the gap 16, 12 with the compact density of
    // macos (list_tile.dart:1035, 1347). The default affinity is the start
    // (radio_list_tile.dart:739-743); padding 0 is the app's contentPadding of zero.
    function test_reference_data(): var {
        return [
            {
                tag: "leading ios",
                platform: Theme.IOS,
                affinity: RadioListTile.Platform,
                padding: false,
                container: [0, 16, 360, 56],
                title: [72, 32, 264, 24],
                box: [16, 24, 40, 40]
            },
            {
                tag: "leading macos",
                platform: Theme.MacOS,
                affinity: RadioListTile.Leading,
                padding: false,
                container: [0, 20, 360, 48],
                title: [60, 32, 276, 24],
                box: [16, 28, 32, 32]
            },
            {
                tag: "trailing ios",
                platform: Theme.IOS,
                affinity: RadioListTile.Trailing,
                padding: false,
                container: [0, 16, 360, 56],
                title: [16, 32, 264, 24],
                box: [296, 24, 40, 40]
            },
            {
                tag: "trailing macos",
                platform: Theme.MacOS,
                affinity: RadioListTile.Trailing,
                padding: false,
                container: [0, 20, 360, 48],
                title: [16, 32, 276, 24],
                box: [304, 28, 32, 32]
            },
            {
                tag: "leading, no padding, ios",
                platform: Theme.IOS,
                affinity: RadioListTile.Leading,
                padding: true,
                container: [0, 16, 360, 56],
                title: [56, 32, 304, 24],
                box: [0, 24, 40, 40]
            },
            {
                tag: "leading, no padding, macos",
                platform: Theme.MacOS,
                affinity: RadioListTile.Leading,
                padding: true,
                container: [0, 20, 360, 48],
                title: [44, 32, 316, 24],
                box: [0, 28, 32, 32]
            }
        ];
    }

    function test_reference(data: var) {
        const stage = createStage(data.platform);
        const tile = stage.tile;
        tile.title = "Title";
        tile.controlAffinity = data.affinity;
        if (data.padding) {
            tile.leftPadding = 0;
            tile.rightPadding = 0;
        }
        for (const checked of [false, true]) {
            tile.checked = checked;
            compareRect(rectOf(tile.background, stage), data.container, "container");
            compareRect(rectOf(tile, stage), data.container, "tile");
            compareRect(rectOf(tile.titleItem, stage), data.title, "title");
            compareRect(rectOf(tile.indicator, stage), data.box, "radio button");
            // the ring of 18 in its middle
            const margin = (data.box[2] - 18) / 2;
            compareRect(rectOf(indicatorOf(tile).ringItem, stage), [data.box[0] + margin, data.box[1] + margin, 18, 18], "ring");
        }
        if (data.affinity !== RadioListTile.Trailing) {
            compare(tile.leadingItem, tile.indicator);
            compare(tile.trailingItem, null);
        } else {
            compare(tile.trailingItem, tile.indicator);
            compare(tile.leadingItem, null);
        }
    }

    // secondary is on the other side of the radio button (radio_list_tile.dart:739-743)
    function test_secondary() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        const icon = createTemporaryObject(iconComponent, stage) as Icon;
        tile.secondary = icon;
        compare(tile.leadingItem, tile.indicator);
        compare(tile.trailingItem, icon);
        compareRect(rectOf(tile.indicator, stage), [16, 24, 40, 40], "radio button at the start");
        compareRect(rectOf(icon, stage), [360 - 24 - 24, 32, 24, 24], "secondary at the end");
        compare(rectOf(tile.titleItem, stage).x, 72);
        compare(tile.titleItem.width, 360 - 72 - 16 - 24 - 24);
        compare(icon.color, stage.Theme.colorScheme.onSurfaceVariant);

        tile.controlAffinity = RadioListTile.Trailing;
        compare(tile.leadingItem, icon);
        compare(tile.trailingItem, tile.indicator);
        compareRect(rectOf(icon, stage), [16, 32, 24, 24], "secondary at the start");
        compareRect(rectOf(tile.indicator, stage), [296, 24, 40, 40], "radio button at the end");
        compare(rectOf(tile.titleItem, stage).x, 56);
    }

    // The radio button in the tile has the tile's checked and shows no state of its own: the
    // tile takes every tap
    function test_radioInTheTile() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        const indicator = indicatorOf(tile);
        verify(!indicator.checked);
        compare(indicator.color, scheme.onSurfaceVariant);
        tile.checked = true;
        verify(indicator.checked);
        tryCompare(indicator, "position", 1);
        compare(indicator.color, scheme.primary);
        mouseMove(tile, 30, 28);
        mousePress(tile, 30, 28);
        testCase.skipIfActivationLost();
        verify(tile.pressed);
        verify(!indicator.hovered);
        verify(!indicator.pressed);
        compare(indicator.reactionItem, null);
        mouseRelease(tile, 30, 28);
    }

    // A disabled tile disables its radio button (radio_list_tile.dart:700, 760)
    function test_disabled() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        tile.title = "Title";
        const indicator = indicatorOf(tile);
        const disabled = Qt.rgba(scheme.onSurface.r, scheme.onSurface.g, scheme.onSurface.b, Math.round(255 * 0.38) / 255);
        tile.enabled = false;
        verify(!indicator.enabled);
        compare(indicator.color, disabled);
        // the title has the disabled color of the tile (tst_listtile.qml)
        compare((tile.titleItem as Text).color, (tile.contentItem as ListTileContent).disabledColor);
        mouseClick(tile, 40, 28);
        verify(!tile.checked);
    }

    // An empty subtitle has no line, and a title that does not fit wraps
    function test_lines() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        compare(tile.height, 56);
        compare(tile.subtitleItem, null);
        tile.subtitle = "Supporting text";
        compare(tile.height, 72);
        verify(tile.subtitleItem);
        tile.subtitle = "";
        compare(tile.height, 56);
        compare(tile.subtitleItem, null);
        tile.title = "A title that is too long for the one line of a tile of this width, so it needs two";
        tryCompare(tile.titleItem as Text, "lineCount", 3);
        compare(tile.height, 3 * 24 + 16);
        tile.titleElide = Text.ElideRight;
        tryCompare(tile, "height", 56);
        // ListTile's titleMaximumLineCount (tst_listtile.qml has the rest)
        compare(tile.titleMaximumLineCount, 2147483647);
        tile.titleMaximumLineCount = 2;
        compare((tile.titleItem as Text).lineCount, 2);
        verify((tile.titleItem as Text).truncated);
        compare(tile.height, 2 * 24 + 16);
    }

    // radio_list_tile.dart:747-753: the texts and icons of a selected tile have the
    // color scheme's secondary
    function test_selected() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        const icon = createTemporaryObject(iconComponent, stage) as Icon;
        tile.secondary = icon;
        compare((tile.titleItem as Text).color, scheme.onSurface);
        tile.selected = true;
        compare((tile.titleItem as Text).color, scheme.secondary);
        compare((tile.subtitleItem as Text).color, scheme.secondary);
        compare(icon.color, scheme.secondary);
        // selected says nothing about the radio button
        verify(!tile.checked);
    }

    function test_mirrored() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(tile.mirrored);
        compare(rectOf(tile.indicator, stage).x, 360 - 16 - 40);
        tile.controlAffinity = RadioListTile.Trailing;
        compare(rectOf(tile.indicator, stage).x, 24);
        compare(rectOf(tile.titleItem, stage).x, 24 + 40 + 16);
    }

    // A tool that looks for what lies at a point finds the content and not the container
    // (ListTileBackground.qml)
    function test_itemsAtAPoint() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        tile.forceActiveFocus(Qt.TabFocusReason);
        compare(tile.childAt(100, 28), tile.contentItem);
    }

    function test_accessibility() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        compare(tile.Accessible.role, Accessible.RadioButton);
        compare(tile.Accessible.name, "Title");
        compare(tile.Accessible.description, "Supporting text");
        verify(tile.Accessible.checkable);
        verify(!tile.Accessible.checked);
        tile.checked = true;
        verify(tile.Accessible.checked);
        tile.checkable = false;
        verify(tile.Accessible.checkable);
        verify(tile.Accessible.checked);
        verify(!tile.Accessible.selected);
        tile.selected = true;
        verify(tile.Accessible.selected);
    }

    name: "RadioListTile"
    when: windowShown
    width: 400
    height: 240

    component Stage: FocusScope {
        id: stage

        property alias tile: tile

        width: 360
        height: 88

        RadioListTile {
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

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
