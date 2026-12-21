// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// ListTile with Theme.nativeLineHeight (decision 0030): the texts of a tile in Apple's system
// font have the font's own lines, and the tile keeps its height. Only the block of the texts
// gets tighter, and the layout places it as it places the source's (listtilelayout.cpp).
TestCase {
    id: testCase

    name: "ListTileNativeLines"
    when: windowShown

    readonly property bool apple: Qt.platform.os === "osx" || Qt.platform.os === "ios"

    function createStage(vertical: int, nativeLineHeight: bool): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.MacOS;
        // the system font by its name: the platform's family is another one with the platform
        // plugin offscreen
        stage.Theme.fontFamily = ".AppleSystemUIFont";
        stage.Theme.brightness = Theme.Light;
        stage.Theme.visualDensity = ({
                vertical: vertical
            });
        stage.Theme.nativeLineHeight = nativeLineHeight;
        return stage;
    }

    // The tops of the two texts and their baselines in the tile
    function placesOf(tile: ListTile): var {
        const title = tile.titleItem as Text;
        const subtitle = tile.subtitleItem as Text;
        const titleTop = title.mapToItem(tile, 0, 0).y;
        const subtitleTop = subtitle.mapToItem(tile, 0, 0).y;
        return {
            titleTop: titleTop,
            subtitleTop: subtitleTop,
            titleBaseline: titleTop + title.baselineOffset,
            subtitleBaseline: subtitleTop + subtitle.baselineOffset
        };
    }

    function test_twoLinesKeepTheirHeight_data() {
        return [
            {
                tag: "-2",
                vertical: -2,
                height: 64
            },
            {
                tag: "0",
                vertical: 0,
                height: 72
            }
        ];
    }

    // The tile keeps its height, and its texts move closer together
    function test_twoLinesKeepTheirHeight(data) {
        const off = createStage(data.vertical, false);
        const on = createStage(data.vertical, true);
        compare(off.tile.height, data.height);
        compare(on.tile.height, data.height);

        const before = placesOf(off.tile);
        const after = placesOf(on.tile);
        // the source's lines: the title's 24 pixels apart, whatever the density
        fuzzyCompare(before.subtitleTop - before.titleTop, 24, 0.001);
        if (!testCase.apple) {
            compare(on.tile.Theme.textTheme.bodyLarge.nativeLineHeight, false);
            compare(after.subtitleTop - after.titleTop, before.subtitleTop - before.titleTop);
            return;
        }
        verify(on.tile.Theme.textTheme.bodyLarge.nativeLineHeight);
        verify(after.subtitleTop - after.titleTop < before.subtitleTop - before.titleTop);
        verify(after.subtitleBaseline - after.titleBaseline < before.subtitleBaseline - before.titleBaseline);
        // the block stays inside the tile, with the tile's least padding
        verify(after.titleTop >= on.tile.minVerticalPadding);
        verify(after.subtitleTop + on.tile.subtitleItem.height <= data.height - on.tile.minVerticalPadding);
    }

    // The distances with the system font of macOS: lines of 19 and 16 pixels (18.844 and
    // 16.484 rounded), where the source has 24 and 20
    function test_macOSDistances_data() {
        return [
            {
                tag: "-2",
                vertical: -2,
                offTops: 24,
                offBaselines: 21.242,
                onTops: 19,
                onBaselines: 16.742
            },
            {
                tag: "0",
                vertical: 0,
                offTops: 24,
                offBaselines: 21.242,
                onTops: 22.258,
                onBaselines: 20
            }
        ];
    }

    // The numbers are those of macOS's system font: the test needs that font drawn, with its
    // ascent and descent at 16 pixels
    function test_macOSDistances(data) {
        metrics.font = createStage(0, false).Theme.textTheme.bodyLarge.font;
        if (Math.abs(metrics.ascent - 15.469) > 0.01 || Math.abs(metrics.descent - 3.375) > 0.01)
            skip("macOS's system font is not drawn here");
        const off = placesOf(createStage(data.vertical, false).tile);
        const on = placesOf(createStage(data.vertical, true).tile);
        fuzzyCompare(off.subtitleTop - off.titleTop, data.offTops, 0.01);
        fuzzyCompare(off.subtitleBaseline - off.titleBaseline, data.offBaselines, 0.01);
        fuzzyCompare(on.subtitleTop - on.titleTop, data.onTops, 0.01);
        fuzzyCompare(on.subtitleBaseline - on.titleBaseline, data.onBaselines, 0.01);
    }

    // A row with a cover of 56 pixels and the paddings an app gives it to keep 8 above and
    // below the cover at -2: 72 high with and without the native lines
    function test_coverRowKeepsItsHeight() {
        for (const nativeLineHeight of [false, true]) {
            const stage = createStage(-2, nativeLineHeight);
            stage.tile.leading = cover.createObject(stage.tile) as Item;
            stage.tile.topPadding = 4;
            stage.tile.bottomPadding = 4;
            compare(stage.tile.height, 72, "native " + nativeLineHeight);
        }
    }

    function test_oneLineKeepsItsHeight_data() {
        return [
            {
                tag: "-2",
                vertical: -2,
                height: 48
            },
            {
                tag: "0",
                vertical: 0,
                height: 56
            }
        ];
    }

    function test_oneLineKeepsItsHeight(data) {
        for (const nativeLineHeight of [false, true]) {
            const stage = createStage(data.vertical, nativeLineHeight);
            stage.tile.subtitle = "";
            compare(stage.tile.height, data.height, "native " + nativeLineHeight);
            const title = stage.tile.titleItem;
            // centered in the tile
            fuzzyCompare(title.mapToItem(stage.tile, 0, 0).y * 2 + title.height, data.height, 0.001);
        }
    }

    // The tile's Label in the place of a leading or trailing text gets the line of the
    // tile's style, not the Label's own, also with native lines: a style in another family
    // keeps the multiple's line where the Label by itself would have the system font's
    function test_labelTakesTheTilesLine() {
        const stage = createStage(0, true);
        const other = createTemporaryObject(otherFamily, testCase) as Item;
        const style = other.Theme.textTheme.labelSmall;
        compare(style.nativeLineHeight, false);
        compare(style.pixelLineHeight, 16);
        stage.tile.leadingAndTrailingTextStyle = style;
        const label = trailingLabel.createObject(stage.tile) as Label;
        stage.tile.trailing = label;
        compare(label.font.family, "Roboto");
        compare(label.lineHeight, 16);
        if (stage.Theme.textTheme.bodyMedium.nativeLineHeight)
            verify(stage.Theme.textTheme.bodyMedium.pixelLineHeightFor(label.font.pixelSize) !== 16);

        // the tile's own style, labelSmall in the system font
        stage.tile.leadingAndTrailingTextStyle = stage.Theme.textTheme.labelSmall;
        compare(label.lineHeight, stage.Theme.textTheme.labelSmall.pixelLineHeight);
        compare(label.font, stage.Theme.textTheme.labelSmall.font);
    }

    component Stage: Item {
        property alias tile: tile

        width: 430
        height: 100

        ListTile {
            id: tile

            width: parent.width
            title: "Title"
            subtitle: "Supporting text"
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: cover

        Rectangle {
            width: 56
            height: 56
            color: "gray"
        }
    }

    FontMetrics {
        id: metrics
    }

    Component {
        id: otherFamily

        Item {
            Theme.fontFamily: "Roboto"
        }
    }

    Component {
        id: trailingLabel

        Label {
            text: "12:00"
        }
    }
}
