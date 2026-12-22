// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3
import "../pixels.js" as Pixels

// ListTile: its rectangles against those the reference measured on the original
// (tools/golden/reference/list_tile/*.json), its colors by state in both themes, and what
// it does with the mouse, a touch, the keyboard and for assistive technology. The layout as
// a function of numbers is tested in tst_listtilelayout.cpp.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. The state is watched from the start of each test; a
    // test that presses calls skipIfActivationLost() after the press, before what it
    // asserts about it. Offscreen the application stays active.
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

    // The reference scenes are set in Roboto. Where a place depends on the baselines of the
    // texts, the test needs that font; it is the one the reference generator uses.
    readonly property bool hasRoboto: roboto.status === FontLoader.Ready

    function createStage(platform: int, sceneHeight: real): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent, {
            height: sceneHeight
        }) as Stage;
        verify(stage);
        stage.Theme.platform = platform;
        stage.Theme.brightness = Theme.Light;
        if (testCase.hasRoboto)
            stage.Theme.fontFamily = roboto.font.family;
        return stage;
    }

    function createIcon(stage: Item, name: string): Icon {
        return createTemporaryObject(iconComponent, stage, {
            name: name
        }) as Icon;
    }

    // The rectangle of an item in the stage's coordinates, as the reference lists it
    function rectOf(item: Item, stage: Item): rect {
        const at = item.mapToItem(stage, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    function compareRect(actual: rect, expected: var, tolerance: real, what: string) {
        fuzzyCompare(actual.x, expected[0], tolerance, what + " x");
        fuzzyCompare(actual.y, expected[1], tolerance, what + " y");
        fuzzyCompare(actual.width, expected[2], tolerance, what + " width");
        fuzzyCompare(actual.height, expected[3], tolerance, what + " height");
    }

    function centerPixel(stage: Item): color {
        const image = grabImage(stage);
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

    // Puts the mouse pointer of the test into the stage beside the tile. Qt Quick hovers
    // what lies where it last saw a pointer, and before the first event of a test that is
    // where the pointer of the desktop happens to be.
    function parkPointer(stage: Item) {
        mouseMove(stage, stage.width - 2, 1);
    }

    function test_defaults() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        compare(tile.leading, null);
        compare(tile.trailing, null);
        compare(tile.title, "");
        compare(tile.subtitle, "");
        verify(!tile.isThreeLine);
        verify(!tile.dense);
        verify(!tile.selected);
        compare(tile.horizontalTitleGap, 16); // list_tile.dart:1035
        compare(tile.minVerticalPadding, 8); // generated/list_tile_defaults_m3.g.dart:15
        compare(tile.minLeadingWidth, 24); // generated/list_tile_defaults_m3.g.dart:14
        compare(tile.minTileHeight, 56); // list_tile.dart:1505
        // generated/list_tile_defaults_m3.g.dart:13
        compare(tile.leftPadding, 16);
        compare(tile.rightPadding, 24);
        compare(tile.topPadding, 0);
        compare(tile.bottomPadding, 0);
        // generated/list_tile_defaults_m3.g.dart:42, 39, 25
        compare(tile.iconColor, stage.Theme.colorScheme.onSurfaceVariant);
        compare(tile.selectedColor, stage.Theme.colorScheme.primary);
        verify(!tile.textColor.valid);
        compare(tile.tileColor.a, 0);
        compare(tile.selectedTileColor.a, 0);
        // no parts without content
        compare(tile.titleItem, null);
        compare(tile.subtitleItem, null);
        compare(tile.leadingItem, null);
        compare(tile.trailingItem, null);
        verify(tile.background);
        // a tile without a title is as high as one with a title
        compare(tile.height, 56);
    }

    // Every scene of the reference: the tile over the full width of a scene 360 wide,
    // centered vertically. Rectangles are [x, y, width, height] in the scene.
    function test_reference_data(): var {
        return [
            {
                // one_line.enabled.ios.light.json (the same in every state and theme)
                tag: "one_line ios",
                platform: Theme.IOS,
                sceneHeight: 88,
                container: [0, 16, 360, 56],
                title: [16, 32, 320, 24]
            },
            {
                // one_line.enabled.macos.light.json
                tag: "one_line macos",
                platform: Theme.MacOS,
                sceneHeight: 88,
                container: [0, 20, 360, 48],
                title: [16, 32, 320, 24]
            },
            {
                // two_line.enabled.ios.light.json
                tag: "two_line ios",
                platform: Theme.IOS,
                sceneHeight: 104,
                subtitleText: "Supporting text",
                needsRoboto: true,
                container: [0, 16, 360, 72],
                title: [16, 29.868, 320, 24],
                subtitle: [16, 53.868, 320, 20]
            },
            {
                // two_line.enabled.macos.light.json
                tag: "two_line macos",
                platform: Theme.MacOS,
                sceneHeight: 104,
                subtitleText: "Supporting text",
                needsRoboto: true,
                container: [0, 20, 360, 64],
                title: [16, 31.868, 320, 24],
                subtitle: [16, 55.868, 320, 20]
            },
            {
                // three_line.enabled.ios.light.json
                tag: "three_line ios",
                platform: Theme.IOS,
                sceneHeight: 120,
                subtitleText: "Supporting text\nSecond line",
                isThreeLine: true,
                needsRoboto: true,
                container: [0, 16, 360, 88],
                title: [16, 25.868, 320, 24],
                subtitle: [16, 49.868, 320, 40]
            },
            {
                // three_line.enabled.macos.light.json
                tag: "three_line macos",
                platform: Theme.MacOS,
                sceneHeight: 120,
                subtitleText: "Supporting text\nSecond line",
                isThreeLine: true,
                needsRoboto: true,
                container: [0, 20, 360, 80],
                title: [16, 28, 320, 24],
                subtitle: [16, 52, 320, 40]
            },
            {
                // leading_trailing.enabled.ios.light.json
                tag: "leading_trailing ios",
                platform: Theme.IOS,
                sceneHeight: 88,
                icons: true,
                container: [0, 16, 360, 56],
                title: [56, 32, 240, 24],
                leading: [16, 32, 24, 24],
                trailing: [312, 32, 24, 24]
            },
            {
                // leading_trailing.enabled.macos.light.json
                tag: "leading_trailing macos",
                platform: Theme.MacOS,
                sceneHeight: 88,
                icons: true,
                container: [0, 20, 360, 48],
                title: [52, 32, 248, 24],
                leading: [16, 32, 24, 24],
                trailing: [312, 32, 24, 24]
            }
        ];
    }

    function test_reference(data: var) {
        // the font lies in the repository and must always load
        if (data.needsRoboto)
            tryVerify(() => testCase.hasRoboto, 5000, "The font of the reference could not be loaded.");
        const stage = createStage(data.platform, data.sceneHeight);
        const tile = stage.tile;
        tile.title = "Title";
        if (data.subtitleText)
            tile.subtitle = data.subtitleText;
        if (data.isThreeLine)
            tile.isThreeLine = true;
        if (data.icons) {
            tile.leading = createIcon(stage, "bookmark_border");
            tile.trailing = createIcon(stage, "more_vert");
        }

        // The measures have three decimals. A baseline here is at most 0.01 pixels off the
        // source's in these two styles (textstyle.h), and the texts move by half of it.
        const tolerance = 0.02;
        compareRect(rectOf(tile.background, stage), data.container, tolerance, "container");
        compareRect(rectOf(tile, stage), data.container, tolerance, "tile");
        compareRect(rectOf(tile.titleItem, stage), data.title, tolerance, "title");
        if (data.subtitle)
            compareRect(rectOf(tile.subtitleItem, stage), data.subtitle, tolerance, "subtitle");
        else
            compare(tile.subtitleItem, null);
        if (data.leading) {
            compare(tile.leadingItem, tile.leading);
            compare(tile.trailingItem, tile.trailing);
            compareRect(rectOf(tile.leadingItem, stage), data.leading, tolerance, "leading");
            compareRect(rectOf(tile.trailingItem, stage), data.trailing, tolerance, "trailing");
        }
    }

    // The baselines the reference measured, with its font: 49.469 for the title of every
    // scene of one line, 68.663 for the subtitle of two_line.enabled.ios.light.json
    function test_baselines() {
        tryVerify(() => testCase.hasRoboto, 5000, "The font of the reference could not be loaded.");
        const oneLine = createStage(Theme.IOS, 88);
        oneLine.tile.title = "Title";
        fuzzyCompare(rectOf(oneLine.tile.titleItem, oneLine).y + (oneLine.tile.titleItem as Text).baselineOffset, 49.469, 0.02);

        const stage = createStage(Theme.IOS, 104);
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        fuzzyCompare(rectOf(tile.titleItem, stage).y + (tile.titleItem as Text).baselineOffset, 47.337, 0.02);
        fuzzyCompare(rectOf(tile.subtitleItem, stage).y + (tile.subtitleItem as Text).baselineOffset, 68.663, 0.02);
    }

    // What holds with any font: the heights by lines and platform (tools/golden/SCENES.md),
    // and that the texts are as wide as the room and as high as their lines
    function test_heights_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                heights: [56, 72, 88],
                dense: [48, 64, 0]
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                heights: [48, 64, 80],
                dense: [40, 0, 0]
            }
        ];
    }

    function test_heights(data: var) {
        const stage = createStage(data.platform, 120);
        const tile = stage.tile;
        tile.title = "Title";
        compare(tile.implicitHeight, data.heights[0]);
        compare(tile.height, data.heights[0]);
        compare(tile.titleItem.width, 320);
        compare(tile.titleItem.height, 24);
        tile.subtitle = "Supporting text";
        compare(tile.height, data.heights[1]);
        compare(tile.subtitleItem.width, 320);
        compare(tile.subtitleItem.height, 20);
        tile.subtitle = "Supporting text\nSecond line";
        tile.isThreeLine = true;
        compare(tile.height, data.heights[2]);
        compare(tile.subtitleItem.height, 40);

        // list_tile.dart:1503-1505 and the sizes 13 and 12 of the texts (:931, :947)
        tile.dense = true;
        compare((tile.titleItem as Text).font.pixelSize, 13);
        compare((tile.subtitleItem as Text).font.pixelSize, 12);
        // 13 * 1.5 = 19.5 and 12 * 1.43 = 17.16, in whole pixels
        compare(tile.titleItem.height, 20);
        compare(tile.subtitleItem.height, 34);
        tile.isThreeLine = false;
        tile.subtitle = "Supporting text";
        // on the desktop the baselines of a dense tile of two lines come so close that the
        // texts are stacked between the paddings (list_tile.dart:1631-1648), and how high
        // that is depends on the font
        if (data.dense[1] > 0)
            compare(tile.height, data.dense[1]);
        tile.subtitle = "";
        compare(tile.height, data.dense[0]);
        compare(tile.minTileHeight, data.dense[0]);
    }

    function test_minTileHeight() {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        tile.title = "Title";
        tile.minTileHeight = 100;
        compare(tile.height, 100);
        compare(tile.titleItem.y, 38);
        tile.minTileHeight = 0;
        // the title between the smallest paddings (list_tile.dart:1611)
        compare(tile.height, 40);
    }

    function test_measuresOfTheApp() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        tile.leading = createIcon(stage, "bookmark_border");
        tile.trailing = createIcon(stage, "more_vert");
        tile.horizontalTitleGap = 8;
        compare(rectOf(tile.titleItem, stage).x, 16 + 24 + 8);
        compare(tile.titleItem.width, 320 - 32 - 32);
        tile.minLeadingWidth = 40;
        compare(rectOf(tile.titleItem, stage).x, 16 + 40 + 8);
        tile.leftPadding = 0;
        tile.rightPadding = 0;
        compare(rectOf(tile.titleItem, stage).x, 40 + 8);
        compare(rectOf(tile.trailingItem, stage).x, 360 - 24);
        tile.topPadding = 10;
        compare(tile.height, 66);
    }

    // A text that is too long wraps, and the tile grows (list_tile.dart:1611)
    function test_longTitleWraps() {
        const stage = createStage(Theme.IOS, 200);
        stage.width = 120;
        const tile = stage.tile;
        tile.title = "Title";
        compare(tile.height, 56);
        tile.title = "A title that is much too long for a tile this narrow";
        verify((tile.titleItem as Text).lineCount > 2);
        compare(tile.titleItem.width, 80);
        compare(tile.titleItem.height, (tile.titleItem as Text).lineCount * 24);
        compare(tile.height, tile.titleItem.height + 16);
    }

    // The deepest visible item at a point of an item, as tools find what lies there with
    // childAt
    function deepChildAt(item: Item, x: real, y: real): Item {
        let found = item;
        let point = Qt.point(x, y);
        let child = found.childAt(point.x, point.y);
        while (child !== null) {
            point = found.mapToItem(child, point.x, point.y);
            found = child;
            child = found.childAt(point.x, point.y);
        }
        return found;
    }

    // subtitleContent and titleContent: items in place of the texts, the source's widgets
    // as title and subtitle (list_tile.dart:443, 464). The height follows whether there is
    // a subtitle and isThreeLine, not the kind of item (list_tile.dart:1499-1509); the
    // layout takes the item's baselineOffset where it takes a text's baseline
    // (list_tile.dart:1630-1640).
    function test_subtitleContent_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 72 // list_tile.dart:1504
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 64 // 72 and the density -2 times 4 (list_tile.dart:1500-1501)
            }
        ];
    }

    function test_subtitleContent(data: var) {
        const stage = createStage(data.platform, 120);
        const tile = stage.tile;
        tile.title = "Title";
        compare(tile.height, data.height - 16);
        const row = createTemporaryObject(buttonRowComponent, stage) as ButtonRow;
        verify(row);
        tile.subtitleContent = row;
        compare(tile.subtitleItem, row);
        compare(row.parent, tile.contentItem);
        compare(tile.height, data.height);
        // as wide as the room of the texts, as high as it is, below the title
        compare(row.width, 320);
        compare(row.height, 20);
        compare(rectOf(row, stage).x, 16);
        verify(row.y >= tile.titleItem.y + tile.titleItem.height);
        verify(row.y + row.height <= tile.height - 8);
        // an item without a baseline (baselineOffset 0) stands as if its bottom were its
        // baseline: the source takes the height of a widget without one
        // (list_tile.dart:1630-1633)
        row.baselineOffset = row.height;
        const bottomY = row.y;
        verify(bottomY !== 0);
        row.baselineOffset = 0;
        compare(row.y, bottomY);
        row.baselineOffset = 15;
        // the strings name the tile for assistive technology, not the content
        compare(tile.Accessible.description, "");
        // what lies at a point of a button is that button, for tools that use childAt
        const at = row.first.mapToItem(tile, 10, 10);
        compare(testCase.deepChildAt(tile, at.x, at.y), row.first);
        const second = row.second.mapToItem(tile, 10, 10);
        compare(testCase.deepChildAt(tile, second.x, second.y), row.second);
        // a button in the content takes its own click
        clickSpy.target = row.first;
        clickSpy.clear();
        mouseClick(row.first);
        compare(clickSpy.count, 1);

        tile.subtitleContent = null;
        compare(tile.subtitleItem, null);
        verify(row.parent !== tile.contentItem);
        compare(tile.height, data.height - 16);
    }

    // titleContent takes the place of the title line; content wins over a string
    function test_titleContent() {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        const titleText = tile.titleItem as Text;
        const subtitleText = tile.subtitleItem as Text;
        const titleY = titleText.y;
        const box = createTemporaryObject(boxComponent, stage) as Rectangle;
        box.height = 24;
        // the baseline of the text it replaces, so that it takes the text's place
        box.baselineOffset = titleText.baselineOffset;
        tile.titleContent = box;
        compare(tile.titleItem, box);
        compare(box.parent, tile.contentItem);
        verify(!titleText.visible);
        compare(box.width, 320);
        compare(box.height, 24);
        compare(rectOf(box, stage).x, 16);
        compare(box.y, titleY);
        compare(tile.height, 72);
        // the strings still name the tile
        compare(tile.Accessible.name, "Title");
        // the content's colors are the app's
        compare(box.color, "#008000");

        // the subtitle string loses against subtitleContent as well
        const row = createTemporaryObject(buttonRowComponent, stage) as ButtonRow;
        tile.subtitleContent = row;
        compare(tile.subtitleItem, row);
        verify(!subtitleText.visible);
        compare(tile.Accessible.description, "Supporting text");

        tile.titleContent = null;
        tile.subtitleContent = null;
        compare(tile.titleItem, titleText);
        compare(tile.subtitleItem, subtitleText);
        verify(titleText.visible);
        verify(subtitleText.visible);
    }

    // The items are in the order of the source's slots, leading, title, subtitle, trailing
    // (list_tile.dart:1346), for the Tab key and assistive technology, whichever came first
    function test_orderOfTheItems() {
        const stage = createStage(Theme.MacOS, 200);
        const tile = stage.tile;
        const trailing = createIcon(stage, "more_vert");
        const subtitle = createIcon(stage, "search");
        const title = createIcon(stage, "check");
        const leading = createIcon(stage, "bookmark_border");
        tile.trailing = trailing;
        tile.subtitleContent = subtitle;
        tile.titleContent = title;
        tile.leading = leading;
        const order = () => [leading, title, subtitle, trailing].map(item => tile.contentItem.children.indexOf(item));
        const places = order();
        verify(places[0] >= 0);
        for (let i = 1; i < 4; ++i)
            verify(places[i] > places[i - 1], places.join(" "));
        // one that comes later
        const another = createIcon(stage, "close");
        tile.leading = another;
        compare(leading.parent, null);
        verify(tile.contentItem.children.indexOf(another) < tile.contentItem.children.indexOf(title));
    }

    // A subtitleContent higher than the room of a tile of two lines: the title and the
    // content are stacked between the smallest paddings (list_tile.dart:1631-1648)
    function test_tallSubtitleContent() {
        const stage = createStage(Theme.IOS, 200);
        const tile = stage.tile;
        tile.title = "Title";
        const column = createTemporaryObject(tallColumnComponent, stage) as Column;
        verify(column);
        tile.subtitleContent = column;
        compare(column.height, 72);
        compare(tile.height, 8 + 24 + 72 + 8);
        compare(column.y, 8 + 24);
        compare(column.width, 320);
    }

    // Outside of a tile; without a parent the icon has the system's theme
    function defaultColor(icon: Icon): color {
        return icon.Theme.dark ? "#ffffffff" : "#dd000000";
    }

    // An item that another one replaces, or that leaves the tile, keeps the place it had and gets
    // the color it has outside of a tile; the tile writes to the new one only
    function test_replacedItems_data(): var {
        return ["leading", "trailing", "titleContent", "subtitleContent"].map(slot => ({
                    tag: slot
                }));
    }

    function test_replacedItems(data: var) {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        tile.title = "Title";
        const first = createIcon(stage, "bookmark_border");
        const second = createIcon(stage, "close");
        second.size = 32;
        tile[data.tag] = first;
        compare(first.color, stage.Theme.colorScheme.onSurfaceVariant);
        const place = Qt.rect(first.x, first.y, first.width, first.height);
        verify(place.x + place.y > 0);

        tile[data.tag] = second;
        compare(first.parent, null);
        compare(first.color, testCase.defaultColor(first));
        compare(second.color, stage.Theme.colorScheme.onSurfaceVariant);
        compare(second.x, data.tag === "trailing" ? 320 - 32 : 0);
        if (data.tag === "leading" || data.tag === "trailing")
            compare(second.y, (tile.contentItem.height - 32) / 2);

        tile[data.tag] = null;
        compare(second.parent, null);
        tile.selected = true;
        stage.width = 300;
        compare(Qt.rect(first.x, first.y, first.width, first.height), place);
        compare(first.color, testCase.defaultColor(first));
        compare(second.color, testCase.defaultColor(second));
    }

    // A color that the app sets on an Icon wins over the tile's, whatever the tile's state is
    // (flutter: widgets/icon.dart:294), and a binding of it stays
    function test_ownIconColor_data(): var {
        return ["leading", "trailing", "titleContent", "subtitleContent"].map(slot => ({
                    tag: slot
                }));
    }

    function test_ownIconColor(data: var) {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        const icon = createTemporaryObject(boundIconComponent, stage) as Icon;
        const error = () => stage.Theme.colorScheme.error;
        tile[data.tag] = icon;
        compare(icon.color, error());
        tile.selected = true;
        compare(icon.color, error());
        tile.enabled = false;
        compare(icon.color, error());
        stage.Theme.brightness = Theme.Dark;
        compare(icon.color, error());
        icon.color = "#00ff00";
        tile.enabled = true;
        compare(icon.color, "#00ff00");
    }

    // The items follow the width of the tile and their own sizes
    function test_itemsFollow() {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        const leading = createTemporaryObject(boxComponent, stage) as Rectangle;
        const trailing = createTemporaryObject(boxComponent, stage) as Rectangle;
        const title = createTemporaryObject(boxComponent, stage) as Rectangle;
        tile.leading = leading;
        tile.trailing = trailing;
        tile.titleContent = title;
        compare(rectOf(title, stage).x, 16 + 40 + 16);
        compare(title.width, 320 - 2 * (40 + 16));
        stage.width = 300;
        compare(rectOf(trailing, stage).x, 300 - 24 - 40);
        compare(title.width, 260 - 2 * (40 + 16));
        leading.width = 60;
        trailing.width = 30;
        trailing.height = 10;
        compare(rectOf(title, stage).x, 16 + 60 + 16);
        compare(title.width, 260 - 76 - 46);
        compare(rectOf(trailing, stage), Qt.rect(300 - 24 - 30, 55, 30, 10));
        title.height = 60;
        compare(tile.height, 76);
        compare(title.y, 8);
    }

    // A row that a view gives to another index has its items where that row has them
    function test_reusedRows() {
        const list = createTemporaryObject(reuseListComponent, testCase.parent) as ReuseList;
        verify(list);
        list.Theme.platform = Theme.IOS;
        testCase.checkReusedRow(list, 0);
        testCase.checkReusedRow(list, 1);
        for (let at = 0; at <= 41; ++at) {
            list.positionViewAtIndex(at, ListView.Beginning);
            waitForRendering(list);
        }
        verify(list.made < 30, "rows made: " + list.made);
        for (let index = 42; index < 45; ++index)
            testCase.checkReusedRow(list, index);
    }

    // The arrow function captures list and index, which qmllint then checks nowhere in this
    // function (CONTRIBUTING.md): the row is checked in one that takes it
    function rowAt(list: ListView, index: int): ListTile {
        tryVerify(() => list.itemAtIndex(index) !== null);
        return list.itemAtIndex(index) as ListTile;
    }

    function checkReusedRow(list: ListView, index: int) {
        const row = testCase.rowAt(list, index);
        const what = "row " + index;
        const size = index % 2 ? 40 : 20;
        compare(row.trailing.x, row.contentItem.width - size, what);
        compare(row.trailing.y, (row.contentItem.height - size) / 2, what);
        compare(row.titleContent.width, row.contentItem.width - size - 16 - 40, what);
        compare(row.titleContent.x, 40, what);
        compare((row.leading as Icon).color, index % 3 === 0 ? row.Theme.colorScheme.primary : row.Theme.colorScheme.onSurfaceVariant, what);
    }

    // A row of a list goes with what is in it: the tile writes nothing to its content items any
    // more, whose own bindings have lost their ids by then
    function test_rowsWithContentGo() {
        failOnWarning(/TypeError/);
        const list = createTemporaryObject(contentListComponent, testCase.parent) as ListView;
        verify(list);
        tryCompare(list, "count", 3);
        verify(list.itemAtIndex(2));
        list.model = 0;
        tryCompare(list, "count", 0);
        wait(0); // the rows are deleted later
    }

    // As wide as the room between leading and trailing, and mirrored
    function test_contentWidth() {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        tile.title = "Title";
        tile.leading = createIcon(stage, "bookmark_border");
        tile.trailing = createIcon(stage, "more_vert");
        const row = createTemporaryObject(buttonRowComponent, stage) as ButtonRow;
        const box = createTemporaryObject(boxComponent, stage) as Rectangle;
        tile.subtitleContent = row;
        tile.titleContent = box;
        compare(rectOf(row, stage).x, 56);
        compare(row.width, 240);
        compare(rectOf(box, stage).x, 56);
        compare(box.width, 240);
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(tile.mirrored);
        // the trailing item at the start: 24 + 24 + 16
        compare(rectOf(row, stage).x, 64);
        compare(row.width, 240);
        compare(rectOf(box, stage).x, 64);
        const at = row.first.mapToItem(tile, 10, 10);
        compare(testCase.deepChildAt(tile, at.x, at.y), row.first);
    }

    // An Icon as content has the tile's icon color, as one in leading or trailing: the
    // source's IconTheme.merge wraps the whole tile (list_tile.dart:1014-1015)
    function test_iconContent() {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        tile.title = "Title";
        const icon = createIcon(stage, "info");
        tile.subtitleContent = icon;
        compare(icon.color, stage.Theme.colorScheme.onSurfaceVariant);
        tile.selected = true;
        compare(icon.color, stage.Theme.colorScheme.primary);
    }

    // titleElide, subtitleElide and subtitleMaximumLineCount are what an app's Text in the
    // source has as overflow and maxLines (list_tile.dart:440-441, 451-453): an ellipsis
    // without maxLines cuts the first line that is too wide, with maxLines the last line
    // allowed (flutter 3.47.9: painting/text_painter.dart:928-943). The tile's height
    // follows the lines that are left.
    function test_elide() {
        const stage = createStage(Theme.IOS, 200);
        stage.width = 120;
        const tile = stage.tile;
        const title = "A title that is much too long for a tile this narrow";
        const subtitle = "A subtitle that is much too long for a tile this narrow";
        compare(tile.titleElide, Text.ElideNone);
        compare(tile.subtitleElide, Text.ElideNone);
        // no limit: the largest int, as Text.maximumLineCount has it
        compare(tile.subtitleMaximumLineCount, 2147483647);

        // the default wraps, and the tile grows (list_tile.dart:1611)
        tile.title = title;
        const titleText = tile.titleItem as Text;
        verify(titleText.lineCount >= 2);
        verify(!titleText.truncated);
        verify(tile.height > 56);

        // one line ending in an ellipsis, the tile at its height of one line
        tile.titleElide = Text.ElideRight;
        compare(titleText.lineCount, 1);
        verify(titleText.truncated);
        compare(titleText.width, 80);
        compare(titleText.height, 24);
        compare(tile.height, 56);

        // the subtitle of a tile of three lines in at most two lines, the second one cut
        tile.isThreeLine = true;
        tile.subtitle = subtitle;
        const subtitleText = tile.subtitleItem as Text;
        verify(subtitleText.lineCount > 2);
        verify(!subtitleText.truncated);
        verify(tile.height > 88);
        tile.subtitleMaximumLineCount = 2;
        tile.subtitleElide = Text.ElideRight;
        compare(subtitleText.lineCount, 2);
        verify(subtitleText.truncated);
        compare(subtitleText.height, 40);
        compare(tile.height, 88); // list_tile.dart:1503

        // maxLines alone cuts after the last line, without an ellipsis (TextOverflow.clip)
        tile.subtitleElide = Text.ElideNone;
        compare(subtitleText.lineCount, 2);
        verify(subtitleText.truncated);
        compare(subtitleText.height, 40);

        // an ellipsis without a limit: one line
        tile.subtitleMaximumLineCount = 2147483647;
        tile.subtitleElide = Text.ElideRight;
        compare(subtitleText.lineCount, 1);
        verify(subtitleText.truncated);
        compare(subtitleText.height, 20);

        // back to wrapping
        tile.titleElide = Text.ElideNone;
        tile.subtitleElide = Text.ElideNone;
        verify(titleText.lineCount >= 2);
        verify(subtitleText.lineCount > 2);
        verify(!titleText.truncated);
        verify(!subtitleText.truncated);
    }

    // titleMaximumLineCount is the title's maxLines, as subtitleMaximumLineCount is the
    // subtitle's (list_tile.dart:440-441): with titleElide Text.ElideRight the last line
    // allowed ends in an ellipsis, without it the lines after it are left out. The tile
    // and the subtitle follow the lines that are drawn.
    function test_titleMaximumLineCount() {
        const stage = createStage(Theme.IOS, 200);
        stage.width = 120;
        const tile = stage.tile;
        compare(tile.titleMaximumLineCount, 2147483647);
        tile.title = "A title that is much too long for a tile this narrow";
        const titleText = tile.titleItem as Text;
        verify(titleText.lineCount > 2);

        // an ellipsis without a limit: one line, as before
        tile.titleElide = Text.ElideRight;
        compare(titleText.lineCount, 1);
        verify(titleText.truncated);
        compare(titleText.height, 24);
        compare(tile.height, 56);

        // two lines, the second ending in an ellipsis; a tile of one line grows to them and
        // centres them (list_tile.dart:1625-1627)
        tile.titleMaximumLineCount = 2;
        compare(titleText.lineCount, 2);
        verify(titleText.truncated);
        compare(titleText.height, 48);
        compare(tile.height, 2 * 8 + 48);
        compare(titleText.y * 2 + titleText.height, tile.contentItem.height);

        // with a subtitle of one line the texts do not fit the targets of two lines and are
        // stacked between the paddings (list_tile.dart:1647-1662)
        tile.subtitle = "Subtitle";
        const subtitleText = tile.subtitleItem as Text;
        compare(subtitleText.lineCount, 1);
        compare(titleText.y, 8);
        compare(subtitleText.y, 8 + 48);
        compare(tile.height, 8 + 48 + 20 + 8);

        // maxLines alone cuts after the last line, without an ellipsis (TextOverflow.clip)
        tile.titleElide = Text.ElideNone;
        compare(titleText.lineCount, 2);
        verify(titleText.truncated);
        compare(titleText.height, 48);
        compare(tile.height, 8 + 48 + 20 + 8);

        // no limit again: an ellipsis gives one line, and the tile is one of two lines
        tile.titleMaximumLineCount = 2147483647;
        tile.titleElide = Text.ElideRight;
        compare(titleText.lineCount, 1);
        compare(titleText.height, 24);
        compare(tile.height, 72);
    }

    function test_elideMirrored() {
        const stage = createStage(Theme.IOS, 200);
        stage.width = 120;
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        const tile = stage.tile;
        tile.title = "A title that is much too long for a tile this narrow";
        tile.subtitle = "A subtitle that is much too long for a tile this narrow";
        tile.isThreeLine = true;
        tile.titleElide = Text.ElideRight;
        tile.subtitleElide = Text.ElideRight;
        tile.subtitleMaximumLineCount = 2;
        const titleText = tile.titleItem as Text;
        const subtitleText = tile.subtitleItem as Text;
        verify(tile.mirrored);
        compare(titleText.effectiveHorizontalAlignment, Text.AlignRight);
        compare(titleText.lineCount, 1);
        verify(titleText.truncated);
        compare(subtitleText.lineCount, 2);
        verify(subtitleText.truncated);
        // the room between the paddings 24 and 16 of a mirrored tile
        compare(rectOf(titleText, stage).x, 24);
        compare(titleText.width, 80);
        compare(tile.height, 88);
    }

    // titleTextStyle and subtitleTextStyle give the font and the height of a line; the color
    // stays the tile's, and a dense tile keeps its sizes 13 and 12 (list_tile.dart:927-955)
    function test_textStyles() {
        const stage = createStage(Theme.IOS, 200);
        const tile = stage.tile;
        const styles = stage.Theme.textTheme;
        const scheme = stage.Theme.colorScheme;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        const title = tile.titleItem as Text;
        const subtitle = tile.subtitleItem as Text;

        // the defaults (generated/list_tile_defaults_m3.g.dart:28, 32): bodyLarge 16 in lines
        // of 24, bodyMedium 14 in lines of 20
        compare(tile.titleTextStyle, styles.bodyLarge);
        compare(tile.subtitleTextStyle, styles.bodyMedium);
        compare(title.font, styles.bodyLarge.font);
        compare(title.font.pixelSize, 16);
        compare(title.height, 24);
        compare(subtitle.font, styles.bodyMedium.font);
        compare(subtitle.font.pixelSize, 14);
        compare(subtitle.height, 20);
        compare(tile.height, 72);

        // titleLarge: 22 in lines of 28 (22 * 1.27, generated/typography_defaults_m3.g.dart:75-
        // 78); bodySmall: 12 in lines of 16 (12 * 1.33, :155-158)
        tile.titleTextStyle = styles.titleLarge;
        tile.subtitleTextStyle = styles.bodySmall;
        compare(title.font, styles.titleLarge.font);
        compare(title.font.pixelSize, 22);
        compare(title.lineHeight, styles.titleLarge.pixelLineHeight);
        compare(title.height, 28);
        compare(subtitle.font, styles.bodySmall.font);
        compare(subtitle.font.pixelSize, 12);
        compare(subtitle.height, 16);

        // the style's color (onSurface in every style of the text theme, typography.cpp) is
        // not used: the subtitle keeps onSurfaceVariant, and textColor, selected and
        // disabled hold (list_tile.dart:928-931, 944-948)
        compare(styles.bodySmall.color, scheme.onSurface);
        compare(title.color, scheme.onSurface);
        compare(subtitle.color, scheme.onSurfaceVariant);
        tile.textColor = "#0000ff";
        compare(title.color, "#0000ff");
        compare(subtitle.color, "#0000ff");
        tile.selected = true;
        compare(title.color, scheme.primary);
        compare(subtitle.color, scheme.primary);
        tile.selected = false;
        tile.enabled = false;
        compare(title.color, "#61000000"); // Colors.black38, theme_data.dart:594
        compare(subtitle.color, "#61000000");
        tile.enabled = true;

        // a dense tile has the sizes 13 and 12 with the styles' multiples for the lines
        // (list_tile.dart:931, 947)
        tile.dense = true;
        compare(title.font.pixelSize, 13);
        compare(title.font.family, styles.titleLarge.font.family);
        compare(title.font.weight, styles.titleLarge.font.weight);
        compare(title.lineHeight, TextLeading.pixelLineHeight(13, styles.titleLarge.lineHeight));
        compare(subtitle.font.pixelSize, 12);
        compare(subtitle.lineHeight, TextLeading.pixelLineHeight(12, styles.bodySmall.lineHeight));
        tile.dense = false;

        // the height of a tile of one line follows a title that needs more: displaySmall
        // has lines of 44 (36 * 1.22, generated/typography_defaults_m3.g.dart:35-38), and
        // 44 + 2 * 8 = 60 (list_tile.dart:1611)
        tile.subtitle = "";
        compare(tile.height, 56);
        tile.titleTextStyle = styles.displaySmall;
        compare(title.height, 44);
        compare(tile.height, 60);
    }

    // A dense tile's sizes 13 and 12 are the styles' copyWith(fontSize: ...), which the
    // MediaQuery's scaler scales as any text (list_tile.dart:927-947; decision 0026): at the
    // text scale 2 fonts of 26 and 24 in lines of 39 (26 * 1.5) and 34 (24 * 1.43)
    function test_denseAtATextScale() {
        const stage = createStage(Theme.IOS, 200);
        stage.Theme.textScale = 2;
        const tile = stage.tile;
        const styles = stage.Theme.textTheme;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        tile.dense = true;
        const title = tile.titleItem as Text;
        const subtitle = tile.subtitleItem as Text;
        compare(title.font, styles.bodyLarge.copyWith(13).font);
        compare(title.font.pixelSize, 26);
        compare(title.lineHeight, 39);
        compare(title.height, 39);
        compare(subtitle.font, styles.bodyMedium.copyWith(12).font);
        compare(subtitle.font.pixelSize, 24);
        compare(subtitle.lineHeight, 34);
        // the line of the size before rounding: bodySmall's 1.33 at 12 * 1.1 = 13.2 is 18
        // (17.56), where the rounded 13 would give 17
        stage.Theme.textScale = 1.1;
        tile.subtitleTextStyle = stage.Theme.textTheme.bodySmall;
        compare(subtitle.font.pixelSize, 13);
        compare(subtitle.lineHeight, 18);
    }

    function test_implicitWidth() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        const titleWidth = tile.titleItem.implicitWidth;
        verify(titleWidth > 0);
        compare(tile.implicitWidth, 16 + titleWidth + 24);
        tile.leading = createIcon(stage, "bookmark_border");
        tile.trailing = createIcon(stage, "more_vert");
        compare(tile.implicitWidth, 16 + 40 + titleWidth + 40 + 24);
    }

    function test_mirrored() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        tile.leading = createIcon(stage, "bookmark_border");
        stage.LayoutMirroring.enabled = true;
        stage.LayoutMirroring.childrenInherit = true;
        verify(tile.mirrored);
        compare(tile.leftPadding, 24);
        compare(tile.rightPadding, 16);
        compare(rectOf(tile.leadingItem, stage).x, 360 - 16 - 24);
        compare(rectOf(tile.titleItem, stage).x, 24);
        compare(tile.titleItem.width, 360 - 24 - 16 - 40);
        compare((tile.titleItem as Text).effectiveHorizontalAlignment, Text.AlignRight);
        tile.trailing = createIcon(stage, "more_vert");
        compare(rectOf(tile.trailingItem, stage).x, 24);
        compare(rectOf(tile.titleItem, stage).x, 24 + 40);
    }

    function test_threeLineItemsAtTheTop() {
        const stage = createStage(Theme.IOS, 120);
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text\nSecond line";
        tile.isThreeLine = true;
        tile.leading = createIcon(stage, "bookmark_border");
        tile.trailing = createIcon(stage, "more_vert");
        // list_tile.dart:140-148, 163
        compare(tile.leadingItem.y, 8);
        compare(tile.trailingItem.y, 8);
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
                disabled: "#62ffffff" // Colors.white38
            }
        ];
    }

    function test_colors(data: var) {
        const stage = createStage(Theme.IOS, 104);
        stage.Theme.brightness = data.brightness;
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        const icon = createIcon(stage, "bookmark_border");
        tile.leading = icon;

        // enabled: generated/list_tile_defaults_m3.g.dart:28, 32, 42, 25
        compare((tile.titleItem as Text).color, scheme.onSurface);
        compare((tile.subtitleItem as Text).color, scheme.onSurfaceVariant);
        compare(icon.color, scheme.onSurfaceVariant);
        compare((tile.background as ListTileSurface).color.a, 0);

        // selected: generated/list_tile_defaults_m3.g.dart:39 for the texts and the
        // icon, and no fill
        tile.selected = true;
        compare((tile.titleItem as Text).color, scheme.primary);
        compare((tile.subtitleItem as Text).color, scheme.primary);
        compare(icon.color, scheme.primary);
        compare((tile.background as ListTileSurface).color.a, 0);
        tile.selectedColor = "#ff0000";
        compare((tile.titleItem as Text).color, "#ff0000");
        compare(icon.color, "#ff0000");
        tile.selectedTileColor = "#00ff00";
        compare((tile.background as ListTileSurface).color, "#00ff00");
        tile.selected = false;
        compare((tile.background as ListTileSurface).color.a, 0);

        // the colors of the app
        tile.textColor = "#0000ff";
        tile.iconColor = "#00ffff";
        tile.tileColor = "#ffff00";
        compare((tile.titleItem as Text).color, "#0000ff");
        compare((tile.subtitleItem as Text).color, "#0000ff");
        compare(icon.color, "#00ffff");
        compare((tile.background as ListTileSurface).color, "#ffff00");
        // the fill of a selected tile is not tileColor (list_tile.dart:831-835)
        tile.selected = true;
        compare((tile.background as ListTileSurface).color, "#00ff00");
        tile.selected = false;

        // disabled: the theme's disabled color, whatever the app's colors are
        // (list_tile.dart:1228-1230)
        tile.enabled = false;
        compare((tile.titleItem as Text).color, data.disabled);
        compare((tile.subtitleItem as Text).color, data.disabled);
        compare(icon.color, data.disabled);
        tile.selected = true;
        compare((tile.titleItem as Text).color, data.disabled);
        compare(icon.color, data.disabled);
    }

    // An Icon in the tile has the tile's icon color also when the app gave it one; any
    // other item is left alone. An item that is replaced is let go.
    function test_iconsFollowTheTile() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        const icon = createIcon(stage, "bookmark_border");
        tile.trailing = icon;
        compare(icon.color, stage.Theme.colorScheme.onSurfaceVariant);
        compare(icon.parent, tile.contentItem);
        compare(icon.width, 24);
        compare(icon.height, 24);

        const box = createTemporaryObject(boxComponent, stage);
        tile.trailing = box;
        compare(tile.trailingItem, box);
        compare(box.parent, tile.contentItem);
        compare(box.color, "#008000");
        compare(box.width, 40);
        compare(rectOf(box, stage).x, 360 - 24 - 40);
        compare(tile.titleItem.width, 320 - 40 - 16);
        verify(icon.parent !== tile.contentItem);

        tile.trailing = null;
        compare(tile.trailingItem, null);
        verify(box.parent !== tile.contentItem);
        compare(tile.titleItem.width, 320);
    }

    // The feedback of the states, in the middle of the container on the surface color. The
    // source's ListTile has the highlight colors of the theme (theme_data.dart:561-562,
    // 595): the reference shows (223, 217, 224) for the focused tile in the light theme
    // (one_line.focused.ios.light.png, the surface (254, 247, 255) under black at 0.12).
    // The states are set on the container itself: a press that is held by the test would
    // be given up whenever the desktop takes the window's pointer away.
    function test_containerStates_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                overlay: 0 // black, theme_data.dart:561-562
                ,
                highlight: 188 // #bcbcbc, theme_data.dart:595
                ,
                splash: 200 // #c8c8c8, theme_data.dart:596
                ,
                highlightAlpha: 0x66
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                overlay: 255 // white
                ,
                highlight: 204 // #cccccc
                ,
                splash: 204 // #cccccc
                ,
                highlightAlpha: 0x40
            }
        ];
    }

    function test_containerStates(data: var) {
        const stage = createTemporaryObject(containerComponent, testCase.parent) as ContainerStage;
        verify(stage);
        stage.Theme.brightness = data.brightness;
        const container = stage.container;
        const surface = stage.Theme.colorScheme.surface;
        const over = (color, value, alpha) => Qt.rgba(color.r + (value / 255 - color.r) * alpha, color.g + (value / 255 - color.g) * alpha, color.b + (value / 255 - color.b) * alpha, 1);
        // The state layer is drawn by a shader, which the software renderer leaves out
        // (it is what the platform plugin offscreen has): there the states are checked and
        // the pixels are not.
        const drawn = stage.GraphicsInfo.api !== GraphicsInfo.Software;
        const shows = expected => !drawn || near(centerPixel(stage), Math.round(expected.r * 255), Math.round(expected.g * 255), Math.round(expected.b * 255));
        parkPointer(stage);
        verify(shows(surface));
        if (data.brightness === Theme.Light)
            verify(near(centerPixel(stage), 254, 247, 255));

        // focused: black or white at 0.12
        container.focused = true;
        tryVerify(() => shows(over(surface, data.overlay, 0.12)));
        if (drawn && data.brightness === Theme.Light)
            verify(near(centerPixel(stage), 223, 217, 224));
        container.focused = false;
        tryVerify(() => shows(surface));

        // hovered (by a mouse, which the tile's HoverSensor finds): black or white at 0.04
        container.hovered = true;
        tryVerify(() => shows(over(surface, data.overlay, 0.04)));
        container.hovered = false;
        tryVerify(() => shows(surface));

        // pressed: the highlight, and once it has grown the ripple in the splash color under
        // it (ink_well.dart:1073-1078, 1132-1135, 1266-1271)
        const alpha = data.highlightAlpha / 255;
        container.pressed = true;
        tryVerify(() => shows(over(over(surface, data.splash, alpha), data.highlight, alpha)), 3000);
        container.pressed = false;
        tryVerify(() => shows(surface), 3000);

        // nothing in a disabled tile
        container.enabled = false;
        container.hovered = true;
        container.focused = true;
        container.pressed = true;
        wait(100);
        verify(shows(surface));
        if (!drawn)
            skip("The pixels of the state layer need a window that draws shaders.");
    }

    // The tile hands its states to its container
    function test_stateFeedback() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        parkPointer(stage);
        verify(!testCase.shown(tile, "hovered"));
        verify(!testCase.shown(tile, "focused"));
        verify(!testCase.shown(tile, "pressed"));

        tile.forceActiveFocus(Qt.TabFocusReason);
        verify(tile.visualFocus);
        verify(testCase.shown(tile, "focused"));
        // a focus that is not from the keyboard is not shown
        stage.before.forceActiveFocus();
        tile.forceActiveFocus(Qt.MouseFocusReason);
        verify(tile.activeFocus);
        verify(!testCase.shown(tile, "focused"));
        stage.before.forceActiveFocus();

        mouseMove(tile, 300, 28);
        verify(testCase.shown(tile, "hovered"));
        mousePress(tile, 120, 20);
        testCase.skipIfActivationLost();
        verify(tile.down);
        verify(testCase.shown(tile, "pressed"));
        compare(testCase.shown(tile, "pressX"), 120);
        compare(testCase.shown(tile, "pressY"), 20);
        // a mouse hovers while it presses
        verify(testCase.shown(tile, "hovered"));
        mouseRelease(tile, 120, 20);
        testCase.skipIfActivationLost();
        verify(!testCase.shown(tile, "pressed"));
        parkPointer(stage);
        verify(!testCase.shown(tile, "hovered"));
    }

    // A touch is no hover
    function test_touchDoesNotHover() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        parkPointer(stage);
        clickSpy.target = tile;
        clickSpy.clear();
        const touch = touchEvent(tile);
        touch.press(0, tile, 100, 28).commit();
        testCase.skipIfActivationLost();
        verify(testCase.shown(tile, "pressed"));
        verify(!testCase.shown(tile, "hovered"));
        touch.release(0, tile, 100, 28).commit();
        testCase.skipIfActivationLost();
        verify(!testCase.shown(tile, "hovered"));
        compare(clickSpy.count, 1);
        // and none while a mouse rests over the tile
        mouseMove(tile, 300, 28);
        verify(testCase.shown(tile, "hovered"));
        touch.press(0, tile, 100, 28).commit();
        testCase.skipIfActivationLost();
        verify(testCase.shown(tile, "pressed"));
        verify(!testCase.shown(tile, "hovered"));
        touch.release(0, tile, 100, 28).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 2);
    }

    function test_disabledShowsNoState() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        tile.enabled = false;
        clickSpy.target = tile;
        clickSpy.clear();
        mouseMove(tile, 300, 28);
        verify(!testCase.shown(tile, "hovered"));
        mouseClick(tile, 180, 28);
        compare(clickSpy.count, 0);
        wait(100);
        verify(near(centerPixel(stage), 254, 247, 255));
    }

    function test_click() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        clickSpy.target = tile;
        clickSpy.clear();
        mouseClick(tile);
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);

        // pressAndHold() is the template's, after its delay on the clock of the desktop
        holdSpy.target = tile;
        verify(holdSpy.valid);
    }

    function test_keyboard() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        verify(tile.focusPolicy & Qt.TabFocus);
        verify(tile.activeFocusOnTab);
        stage.before.forceActiveFocus();
        verify(stage.before.activeFocus);
        testCase.tabTo(tile);
        verify(tile.activeFocus);
        verify(tile.visualFocus);

        clickSpy.target = tile;
        clickSpy.clear();
        keyClick(Qt.Key_Space);
        compare(clickSpy.count, 1);
        keyClick(Qt.Key_Return);
        compare(clickSpy.count, 2);
        keyClick(Qt.Key_Enter);
        compare(clickSpy.count, 3);

        // a disabled tile is not reached
        stage.before.forceActiveFocus();
        tile.enabled = false;
        verify(!tile.activeFocusOnTab || !tile.enabled);
        keyClick(Qt.Key_Tab);
        verify(!tile.activeFocus);
    }

    // interactive false is the source's tile without onTap and onLongPress: its InkWell
    // takes nothing (list_tile.dart:989-990), shows no state, has the basic cursor
    // (:971-973), and the tile stays enabled with the colors of an enabled tile
    function test_interactive() {
        const stage = createStage(Theme.IOS, 104);
        const scheme = stage.Theme.colorScheme;
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        const icon = createIcon(stage, "bookmark_border");
        tile.leading = icon;
        verify(tile.interactive);
        tile.interactive = false;
        verify(tile.enabled);
        verify(!(tile.background as ListTileSurface).interactive);
        clickSpy.target = tile;
        clickSpy.clear();
        holdSpy.target = tile;
        holdSpy.clear();
        parkPointer(stage);

        // the colors of an enabled tile (generated/list_tile_defaults_m3.g.dart:28, 32, 42)
        compare((tile.titleItem as Text).color, scheme.onSurface);
        compare((tile.subtitleItem as Text).color, scheme.onSurfaceVariant);
        compare(icon.color, scheme.onSurfaceVariant);

        // the mouse: no hover, no press, no click, no long press
        mouseMove(tile, 300, 36);
        verify(!testCase.shown(tile, "hovered"));
        mousePress(tile, 120, 20);
        verify(!tile.down);
        verify(!testCase.shown(tile, "pressed"));
        wait(Application.styleHints.mousePressAndHoldInterval + 100);
        mouseRelease(tile, 120, 20);
        compare(holdSpy.count, 0);
        mouseClick(tile, 180, 36);
        compare(clickSpy.count, 0);

        // a touch
        const touch = touchEvent(tile);
        touch.press(0, tile, 100, 36).commit();
        verify(!tile.down);
        verify(!testCase.shown(tile, "pressed"));
        touch.release(0, tile, 100, 36).commit();
        compare(clickSpy.count, 0);

        // the keyboard: Tab passes it by, and a focus given to it anyway is not shown and
        // activates nothing (the setting of macOS that keeps Tab to text fields and lists
        // is why the chain is checked and not a pressed Tab)
        compare(tile.focusPolicy, Qt.NoFocus);
        verify(!tile.activeFocusOnTab);
        verify(stage.before.nextItemInFocusChain(true) !== tile);
        tile.forceActiveFocus(Qt.TabFocusReason);
        verify(tile.activeFocus);
        verify(!testCase.shown(tile, "focused"));
        keyClick(Qt.Key_Space);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        compare(clickSpy.count, 0);

        // a list item for assistive technology still
        compare(tile.Accessible.role, Accessible.ListItem);

        // back: everything as before
        stage.before.forceActiveFocus();
        tile.interactive = true;
        verify((tile.background as ListTileSurface).interactive);
        compare(tile.focusPolicy, Qt.TabFocus);
        verify(tile.activeFocusOnTab);
        // the chain follows the system's setting too: where Tab reaches only text fields
        // and lists (macOS without full keyboard access) it skips every tile
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            compare(stage.before.nextItemInFocusChain(true), tile);
        testCase.tabTo(tile);
        verify(testCase.shown(tile, "focused"));
        keyClick(Qt.Key_Space);
        keyClick(Qt.Key_Return);
        compare(clickSpy.count, 2);
        stage.before.forceActiveFocus();
        mouseMove(tile, 300, 36);
        verify(testCase.shown(tile, "hovered"));
        mousePress(tile, 120, 20);
        testCase.skipIfActivationLost();
        verify(testCase.shown(tile, "pressed"));
        mouseRelease(tile, 120, 20);
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 3);
        touch.press(0, tile, 100, 36).commit();
        verify(testCase.shown(tile, "pressed"));
        touch.release(0, tile, 100, 36).commit();
        compare(clickSpy.count, 4);
    }

    // An item in the tile keeps taking its own input when the tile takes none, as the
    // children of the source's inactive InkWell do
    function test_interactiveKeepsTheItems() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        tile.interactive = false;
        const button = createTemporaryObject(iconButtonComponent, stage) as IconButton;
        verify(button);
        tile.trailing = button;
        clickSpy.target = button;
        clickSpy.clear();
        mouseClick(button);
        compare(clickSpy.count, 1);
    }

    // dimmed is the source's enabled false: the look of a disabled tile that takes nothing,
    // while the button in it works (list_tile.dart:628, 987-993)
    function test_dimmed() {
        const stage = createStage(Theme.IOS, 88);
        const tile = stage.tile;
        tile.title = "Title";
        const icon = createIcon(stage, "bookmark_border");
        tile.leading = icon;
        const button = createTemporaryObject(iconButtonComponent, stage) as IconButton;
        tile.trailing = button;
        tile.dimmed = true;
        verify(tile.enabled);
        tryCompare(tile.titleItem, "color", stage.Theme.disabledColor);
        compare(icon.color, stage.Theme.disabledColor);
        // and so has the button's, though it works (list_tile.dart:898-904)
        compare(button.color, stage.Theme.disabledColor);
        tryCompare(button.iconItem as Icon, "color", stage.Theme.disabledColor); // it fades

        clickSpy.target = tile;
        clickSpy.clear();
        mouseClick(tile, 120, 20);
        tile.forceActiveFocus(Qt.TabFocusReason);
        verify(!testCase.shown(tile, "focused"));
        keyClick(Qt.Key_Space);
        keyClick(Qt.Key_Return);
        compare(clickSpy.count, 0);
        verify(!tile.activeFocusOnTab);

        clickSpy.target = button;
        clickSpy.clear();
        mouseClick(button);
        compare(clickSpy.count, 1);

        // in a selected tile it has that color, an own one wins, and outside it is itself again
        tile.dimmed = false;
        tile.selected = true;
        compare(button.color, stage.Theme.colorScheme.primary);
        button.color = "#008000";
        tryCompare(button.iconItem as Icon, "color", "#008000");
        const other = createTemporaryObject(iconButtonComponent, stage) as IconButton;
        tile.trailing = other;
        compare(other.color, stage.Theme.colorScheme.primary);
        tile.trailing = null;
        compare(other.color, other.Theme.colorScheme.onSurfaceVariant);
    }

    function hasDelegate(view: ListView, index: int): bool {
        return view.itemAtIndex(index) !== null;
    }

    function waitForDelegate(view: ListView, index: int) {
        tryVerify(() => testCase.hasDelegate(view, index));
    }

    function isScrolled(view: ListView): bool {
        return view.contentY > 0;
    }

    function waitForScrolled(view: ListView) {
        tryVerify(() => testCase.isScrolled(view));
    }

    // A tile that is not interactive takes no hover and no wheel: an item in it and the
    // list around it keep their hover, and the wheel over it scrolls the list
    function test_interactiveLetsHoverAndWheelThrough() {
        const list = createTemporaryObject(listComponent, testCase.parent) as TileList;
        verify(list);
        const view = list.view;
        tryCompare(view, "count", 20);
        testCase.waitForDelegate(view, 1);
        verify(view.contentHeight > view.height);
        const tile = view.itemAtIndex(1) as ListTile;
        verify(tile);
        verify(!tile.interactive);
        const box = tile.trailing;
        verify(box);
        mouseMove(list, list.width - 2, list.height - 2);
        mouseMove(tile, 100, tile.height / 2);
        verify(list.hover.hovered);
        verify(list.area.containsMouse);
        verify(!testCase.shown(tile, "hovered"));
        const onBox = box.mapToItem(tile, box.width / 2, box.height / 2);
        mouseMove(tile, onBox.x, onBox.y);
        verify((box as HoverBox).hover.hovered);
        verify(list.hover.hovered);
        verify(list.area.containsMouse);

        // a wheel step down over the tile
        compare(view.contentY, 0);
        mouseWheel(tile, 100, tile.height / 2, 0, -120);
        testCase.waitForScrolled(view);
    }

    function test_accessibility() {
        const stage = createStage(Theme.IOS, 104);
        const tile = stage.tile;
        tile.title = "Title";
        tile.subtitle = "Supporting text";
        compare(tile.Accessible.role, Accessible.ListItem);
        compare(tile.Accessible.name, "Title");
        compare(tile.Accessible.description, "Supporting text");
        verify(tile.Accessible.selectable);
        verify(!tile.Accessible.selected);
        tile.selected = true;
        verify(tile.Accessible.selected);
        // the texts are not items of their own for assistive technology
        verify(tile.titleItem.Accessible.ignored);
        verify(tile.subtitleItem.Accessible.ignored);
    }

    name: "ListTile"
    when: windowShown
    width: 400
    height: 240

    FontLoader {
        id: roboto

        source: "../../../tools/golden/fonts/Roboto-Regular.ttf"
    }

    component Stage: FocusScope {
        id: stage

        property alias tile: tile
        property alias before: before

        width: 360
        height: 88

        Rectangle {
            anchors.fill: parent
            color: stage.Theme.colorScheme.surface
        }

        Item {
            id: before

            activeFocusOnTab: true
        }

        ListTile {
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

    component ContainerStage: Rectangle {
        id: containerStage

        property alias container: container

        width: 100
        height: 100
        color: containerStage.Theme.colorScheme.surface

        ListTileBackground {
            id: container

            y: 20
            width: 100
            height: 60
        }
    }

    Component {
        id: containerComponent

        ContainerStage {}
    }

    Component {
        id: iconComponent

        Icon {}
    }

    // Two small buttons in a row, with the baseline of their labels
    component ButtonRow: Row {
        property alias first: first
        property alias second: second

        spacing: 8
        // the baseline of a label in buttons 20 high, as an app sets it from its first label
        baselineOffset: 15

        T.Button {
            id: first

            implicitWidth: 60
            implicitHeight: 20
        }

        T.Button {
            id: second

            implicitWidth: 60
            implicitHeight: 20
        }
    }

    Component {
        id: buttonRowComponent

        ButtonRow {}
    }

    Component {
        id: tallColumnComponent

        Column {
            Repeater {
                model: 3

                Rectangle {
                    width: 100
                    height: 24
                }
            }
        }
    }

    // An item with its own hover watcher
    component HoverBox: Rectangle {
        property alias hover: boxHover

        width: 24
        height: 24
        color: "#008000"

        HoverHandler {
            id: boxHover
        }
    }

    // A list of tiles that are not interactive, higher than the view, with a hover
    // watcher of its own and inside a hovering MouseArea
    component TileList: Item {
        property alias view: view
        property alias hover: listHover
        property alias area: listArea

        width: 360
        height: 200

        MouseArea {
            id: listArea

            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.NoButton

            ListView {
                id: view

                anchors.fill: parent
                model: 20

                HoverHandler {
                    id: listHover
                }

                delegate: ListTile {
                    required property int index

                    width: ListView.view.width
                    interactive: false
                    title: "Row " + index

                    trailing: HoverBox {}
                }
            }
        }
    }

    Component {
        id: listComponent

        TileList {}
    }

    Component {
        id: iconButtonComponent

        IconButton {
            text: "More"
            icon.name: "more_vert"
        }
    }

    Component {
        id: contentListComponent

        ListView {
            width: 360
            height: 400
            model: 3
            delegate: ListTile {
                width: 360
                leading: Item {
                    id: before

                    implicitWidth: 20
                    implicitHeight: 20

                    Rectangle {
                        x: before.x
                        width: before.width
                    }
                }
                trailing: Icon {
                    id: after

                    name: after.x < 0 ? "" : "close"
                }
                titleContent: Item {
                    id: above

                    implicitHeight: 20

                    Rectangle {
                        width: above.width
                        height: 20
                    }
                }
                subtitleContent: Item {
                    id: below

                    implicitHeight: 20

                    Rectangle {
                        width: below.width
                        height: 20
                    }
                }
            }
        }
    }

    Component {
        id: boundIconComponent

        Icon {
            name: "close"
            color: Theme.colorScheme.error
        }
    }

    component ReuseList: ListView {
        id: reuseList

        property int made: 0

        width: 360
        height: 200
        model: 60
        reuseItems: true
        cacheBuffer: 0
        delegate: ListTile {
            id: reused

            required property int index

            width: ListView.view.width
            selected: reused.index % 3 === 0
            leading: Icon {
                name: "close"
            }
            titleContent: Item {
                implicitHeight: 20
            }
            trailing: Rectangle {
                width: reused.index % 2 ? 40 : 20
                height: width
            }

            Component.onCompleted: ++reuseList.made
        }
    }

    Component {
        id: reuseListComponent

        ReuseList {}
    }

    Component {
        id: boxComponent

        Rectangle {
            width: 40
            height: 20
            color: "#008000"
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
