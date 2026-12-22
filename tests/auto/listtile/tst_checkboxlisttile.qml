// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// CheckboxListTile: its rectangles with the check box at the end, at the start and at
// the start without a content padding (the scenes list_tile/checkbox and
// list_tile/checkbox_leading, tools/golden/SCENES.md), that it toggles in the source's
// order, the check box of a disabled tile, and what it shares with ListTile, whose tests
// cover the layout and the states (tst_listtile.qml).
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

    function indicatorOf(tile: CheckboxListTile): CheckBoxIndicator {
        const indicator = tile.indicator as CheckBoxIndicator;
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
        compare(tile.checkState, Qt.Unchecked);
        verify(!tile.tristate);
        verify(tile.checkable);
        verify(!tile.isError);
        compare(tile.controlAffinity, CheckboxListTile.Platform);
        verify(!tile.checkBoxLeading);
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
        compare(tile.trailingItem, tile.indicator);
        const indicator = indicatorOf(tile);
        // MaterialTapTargetSize.shrinkWrap on every platform (checkbox_list_tile.dart:561)
        verify(!indicator.padded);
        compare(indicator.width, 40);
        compare(indicator.height, 40);
    }

    // Rectangles are [x, y, width, height] in a scene of 360 by 88 with the tile over the
    // full width, centered vertically. The tile is 56 high on ios and 48 on macos
    // (list_tile.dart:1499-1506), the check box 40 by 40 (checkbox.dart:549-559,
    // checkbox_list_tile.dart:561) in the middle of the tile's height; the content padding
    // 16 at the start and 24 at the end (generated/list_tile_defaults_m3.g.dart:13), the
    // gap 16, 12 with the compact density of macos (list_tile.dart:1035, 1347). The same
    // rectangles as list_tile/switch has, with the check box's 40 in place of the
    // switch's 60. Affinity leading puts the check box at the start
    // (checkbox_list_tile.dart:599-602); padding 0 is the app's contentPadding of zero.
    function test_reference_data(): var {
        return [
            {
                tag: "trailing ios",
                platform: Theme.IOS,
                affinity: CheckboxListTile.Platform,
                padding: false,
                container: [0, 16, 360, 56],
                title: [16, 32, 264, 24],
                box: [296, 24, 40, 40]
            },
            {
                tag: "trailing macos",
                platform: Theme.MacOS,
                affinity: CheckboxListTile.Trailing,
                padding: false,
                container: [0, 20, 360, 48],
                title: [16, 32, 268, 24],
                box: [296, 24, 40, 40]
            },
            {
                tag: "leading ios",
                platform: Theme.IOS,
                affinity: CheckboxListTile.Leading,
                padding: false,
                container: [0, 16, 360, 56],
                title: [72, 32, 264, 24],
                box: [16, 24, 40, 40]
            },
            {
                tag: "leading macos",
                platform: Theme.MacOS,
                affinity: CheckboxListTile.Leading,
                padding: false,
                container: [0, 20, 360, 48],
                title: [68, 32, 268, 24],
                box: [16, 24, 40, 40]
            },
            {
                tag: "leading, no padding, ios",
                platform: Theme.IOS,
                affinity: CheckboxListTile.Leading,
                padding: true,
                container: [0, 16, 360, 56],
                title: [56, 32, 304, 24],
                box: [0, 24, 40, 40]
            },
            {
                tag: "leading, no padding, macos",
                platform: Theme.MacOS,
                affinity: CheckboxListTile.Leading,
                padding: true,
                container: [0, 20, 360, 48],
                title: [52, 32, 308, 24],
                box: [0, 24, 40, 40]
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
            compareRect(rectOf(tile.indicator, stage), data.box, "check box");
            // the painted box of 18 in the middle of the 40 (checkbox.dart:873)
            compareRect(rectOf(indicatorOf(tile).boxItem, stage), [data.box[0] + 11, data.box[1] + 11, 18, 18], "box");
        }
        if (data.affinity === CheckboxListTile.Leading) {
            compare(tile.leadingItem, tile.indicator);
            compare(tile.trailingItem, null);
        } else {
            compare(tile.trailingItem, tile.indicator);
            compare(tile.leadingItem, null);
        }
    }

    // secondary is on the other side of the check box (checkbox_list_tile.dart:599-602)
    function test_secondary() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        const icon = createTemporaryObject(iconComponent, stage) as Icon;
        tile.secondary = icon;
        compare(tile.leadingItem, icon);
        compare(tile.trailingItem, tile.indicator);
        compareRect(rectOf(icon, stage), [16, 32, 24, 24], "secondary at the start");
        compare(rectOf(tile.titleItem, stage).x, 56);
        compare(icon.color, stage.Theme.colorScheme.onSurfaceVariant);

        tile.controlAffinity = CheckboxListTile.Leading;
        compare(tile.leadingItem, tile.indicator);
        compare(tile.trailingItem, icon);
        compareRect(rectOf(tile.indicator, stage), [16, 24, 40, 40], "check box at the start");
        compareRect(rectOf(icon, stage), [360 - 24 - 24, 32, 24, 24], "secondary at the end");
        compare(rectOf(tile.titleItem, stage).x, 72);
        compare(tile.titleItem.width, 360 - 72 - 16 - 24 - 24);

        tile.controlAffinity = CheckboxListTile.Trailing;
        compare(tile.leadingItem, icon);
        compareRect(rectOf(tile.indicator, stage), [296, 24, 40, 40], "check box at the end");
    }

    // The check box in the tile: CheckBoxIndicator's colors (tst_checkbox.qml), with the
    // tile's checkState and isError
    function test_checkBoxInTheTile() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        const indicator = indicatorOf(tile);
        const box = indicator.boxItem as Rectangle;
        compare(indicator.checkState, Qt.Unchecked);
        compare(box.color.a, 0);
        compare((indicator.sideItem as Rectangle).border.color, scheme.onSurfaceVariant);
        tile.checked = true;
        compare(indicator.checkState, Qt.Checked);
        tryCompare(indicator, "position", 1);
        compare(box.color, scheme.primary);
        compare(indicator.checkColor, scheme.onPrimary);
        tile.isError = true;
        verify(indicator.isError);
        compare(box.color, scheme.error);
        // the check box shows no reaction of its own: the tile takes every tap
        verify(!indicator.hovered);
        verify(!indicator.focused);
        verify(!indicator.pressed);
    }

    // A disabled tile disables its check box (checkbox_list_tile.dart:553, 618): the
    // disabled colors of generated/checkbox_defaults_m3.g.dart:23-25, 51-53, 70
    function test_disabledCheckBox() {
        const stage = createStage(Theme.IOS);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        tile.title = "Title";
        const indicator = indicatorOf(tile);
        const box = indicator.boxItem as Rectangle;
        const side = indicator.sideItem as Rectangle;
        const disabled = Qt.rgba(scheme.onSurface.r, scheme.onSurface.g, scheme.onSurface.b, Math.round(255 * 0.38) / 255);
        tile.enabled = false;
        verify(!indicator.enabled);
        compare(side.border.color, disabled);
        tile.checked = true;
        tryCompare(indicator, "position", 1);
        compare(box.color, disabled);
        compare(indicator.checkColor, scheme.surface);
        // the title has the disabled color of the tile (tst_listtile.qml)
        compare((tile.titleItem as Text).color, (tile.contentItem as ListTileContent).disabledColor);
    }

    // ListTile's titleElide and titleMaximumLineCount (tst_listtile.qml has the rest): a
    // title of two lines at most, the second ending in an ellipsis
    function test_titleMaximumLineCount() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "A title that is too long for the one line of a tile of this width, so it needs more";
        const titleText = tile.titleItem as Text;
        verify(titleText.lineCount > 2);
        compare(tile.titleMaximumLineCount, 2147483647);
        tile.titleElide = Text.ElideRight;
        compare(titleText.lineCount, 1);
        compare(tile.height, 56);
        tile.titleMaximumLineCount = 2;
        compare(titleText.lineCount, 2);
        verify(titleText.truncated);
        compare(tile.height, 2 * 24 + 16);
    }

    // checkbox_list_tile.dart:604-611: the texts and icons of a selected tile have the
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
        // selected says nothing about the check box
        verify(!tile.checked);
    }

    function test_mirrored() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(tile.mirrored);
        compare(rectOf(tile.indicator, stage).x, 24);
        compare(rectOf(tile.titleItem, stage).x, 24 + 40 + 16);
        tile.controlAffinity = CheckboxListTile.Leading;
        compare(rectOf(tile.indicator, stage).x, 360 - 16 - 40);
    }

    // A tap anywhere toggles it, on the check box too (the known deviation: the tile takes
    // every tap), in the source's order (checkbox_list_tile.dart:532-542)
    function test_tapToggles() {
        const stage = createStage(Theme.IOS);
        const tile = stage.tile;
        tile.title = "Title";
        toggledSpy.target = tile;
        toggledSpy.clear();
        clickSpy.target = tile;
        clickSpy.clear();

        mouseClick(tile, 40, 28);
        testCase.skipIfActivationLost();
        verify(tile.checked);
        compare(toggledSpy.count, 1);
        compare(clickSpy.count, 1);
        // on the check box
        mouseClick(tile, 316, 28);
        testCase.skipIfActivationLost();
        verify(!tile.checked);
        compare(toggledSpy.count, 2);

        tile.tristate = true;
        mouseClick(tile, 40, 28);
        compare(tile.checkState, Qt.Checked);
        mouseClick(tile, 40, 28);
        compare(tile.checkState, Qt.PartiallyChecked);
        mouseClick(tile, 40, 28);
        compare(tile.checkState, Qt.Unchecked);
        // the template emits no toggled() for a tristate tile; clicked() it does
        compare(toggledSpy.count, 2);
        compare(clickSpy.count, 5);

        // setting it is no toggling by the user
        tile.tristate = false;
        tile.checked = true;
        compare(toggledSpy.count, 2);

        tile.enabled = false;
        mouseClick(tile, 40, 28);
        verify(tile.checked);
        compare(toggledSpy.count, 2);
        compare(clickSpy.count, 5);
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
        // the check box itself takes no focus (checkbox_list_tile.dart:550)
        verify(!indicatorOf(tile).focused);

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

    // One element, as the source's MergeSemantics makes it (checkbox_list_tile.dart:609)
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
        verify(!tile.Accessible.checkStateMixed);
        tile.tristate = true;
        tile.checkState = Qt.PartiallyChecked;
        verify(!tile.Accessible.checked);
        verify(tile.Accessible.checkStateMixed);
        verify(!tile.Accessible.selected);
        tile.selected = true;
        verify(tile.Accessible.selected);
    }

    name: "CheckboxListTile"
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

        CheckboxListTile {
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
