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

    // A tile of the given lines at a density and a text scale, with or without a cover of 56
    // pixels before the texts
    function createScene(vertical: int, nativeLineHeight: bool, scale: real, lines: int, cover56: bool, dense: bool): ListTile {
        const stage = createStage(vertical, nativeLineHeight);
        stage.Theme.textScale = scale;
        const tile = stage.tile;
        tile.dense = dense;
        if (lines === 1)
            tile.subtitle = "";
        tile.isThreeLine = lines === 3;
        if (lines === 3)
            tile.subtitle = "Supporting text that is long enough to wrap onto a second line of the tile";
        if (cover56)
            tile.leading = cover.createObject(tile) as Item;
        return tile;
    }

    // The source's places of a title and a subtitle (list_tile.dart:1500-1505, 1620-1648),
    // or with the targets of two lines that follow the density (decision 0030), from the
    // measured texts: the tops in the content and the content's height
    function sourcePlaces(tile: ListTile, vertical: int, follow: bool): var {
        const title = tile.titleItem as Text;
        const subtitle = tile.subtitleItem as Text;
        const padding = tile.minVerticalPadding;
        const three = tile.isThreeLine;
        const height = (three ? (tile.dense ? 76 : 88) : (tile.dense ? 64 : 72)) + 4 * vertical;
        const titleTarget = three ? (tile.dense ? 22 : 28) : (tile.dense ? 28 : 32) + (follow ? vertical : 0);
        const subtitleTarget = (three ? (tile.dense ? 42 : 48) : (tile.dense ? 48 : 52)) + (follow && !three ? 3 : 2) * vertical;
        const targetTitleY = titleTarget - title.baselineOffset;
        const targetSubtitleY = subtitleTarget - subtitle.baselineOffset;
        const halfOverlap = Math.max(targetTitleY + title.height - targetSubtitleY, 0) / 2;
        const titleY = targetTitleY - halfOverlap;
        const subtitleY = targetSubtitleY + halfOverlap;
        const compact = titleY < padding || subtitleY + subtitle.height + padding > height;
        return {
            compact: compact,
            titleY: compact ? padding : titleY,
            subtitleY: compact ? padding + title.height : subtitleY,
            height: compact ? 2 * padding + title.height + subtitle.height : height
        };
    }

    // How far the middle between the top of the title's capitals and the subtitle's baseline
    // lies below the middle of the tile
    function blockBelowCenter(tile: ListTile): real {
        const title = tile.titleItem as Text;
        metrics.font = title.font;
        const places = placesOf(tile);
        return (places.titleBaseline - metrics.capitalHeight + places.subtitleBaseline) / 2 - tile.height / 2;
    }

    function test_twoLinesStayCentered_data() {
        const rows = [];
        for (const scale of [1, 19 / 17, 23 / 17]) {
            for (const dense of [false, true]) {
                for (let vertical = -4; vertical <= 2; ++vertical) {
                    rows.push({
                        tag: (dense ? "dense " : "") + vertical + " at " + scale.toFixed(3),
                        vertical: vertical,
                        scale: scale,
                        dense: dense
                    });
                }
            }
        }
        return rows;
    }

    // With native lines the texts of two lines keep the place they have at the density 0
    // against the middle of the tile, with and without a cover; where they do not fit they
    // are stacked between the paddings, as without the input
    function test_twoLinesStayCentered(data) {
        for (const cover56 of [false, true]) {
            const tile = createScene(data.vertical, true, data.scale, 2, cover56, data.dense);
            if (!tile.Theme.textTheme.bodyLarge.nativeLineHeight)
                skip("native lines are not in effect here");
            const content = tile.contentItem;
            const title = tile.titleItem as Text;
            const subtitle = tile.subtitleItem as Text;
            const expected = sourcePlaces(tile, data.vertical, true);
            const message = "cover " + cover56;
            fuzzyCompare(title.y, expected.titleY, 0.001, message);
            fuzzyCompare(subtitle.y, expected.subtitleY, 0.001, message);
            fuzzyCompare(content.height, expected.height, 0.001, message);
            // apart and inside the tile
            verify(title.y + title.height <= subtitle.y + 0.001, message);
            verify(title.y >= 0 && subtitle.y + subtitle.height <= content.height + 0.001, message);
            if (expected.compact)
                continue;
            const atZero = createScene(0, true, data.scale, 2, cover56, data.dense);
            verify(!sourcePlaces(atZero, 0, true).compact);
            fuzzyCompare(blockBelowCenter(tile), blockBelowCenter(atZero), 0.001, message);
            // a dense tile sits 1.4 below at 0 already, as the source's does
            if (data.scale === 1 && !data.dense)
                verify(Math.abs(blockBelowCenter(tile)) < 0.6, message + ": " + blockBelowCenter(tile));
        }
    }

    // Without the input every place is the source's
    function test_twoLinesWithoutNativeLines(data) {
        for (const cover56 of [false, true]) {
            const tile = createScene(data.vertical, false, data.scale, 2, cover56, data.dense);
            const expected = sourcePlaces(tile, data.vertical, false);
            const message = "cover " + cover56;
            fuzzyCompare(tile.titleItem.y, expected.titleY, 0.001, message);
            fuzzyCompare(tile.subtitleItem.y, expected.subtitleY, 0.001, message);
            fuzzyCompare(tile.contentItem.height, expected.height, 0.001, message);
        }
    }

    function test_twoLinesWithoutNativeLines_data() {
        return test_twoLinesStayCentered_data();
    }

    // Tiles of one and three lines place their texts as the source does with native lines
    // too: the same places with the targets of the source as with the input's
    function test_oneAndThreeLinesKeepTheSourcesPlaces(data) {
        for (const lines of [1, 3]) {
            for (const cover56 of [false, true]) {
                const tile = createScene(data.vertical, true, data.scale, lines, cover56, data.dense);
                const title = tile.titleItem as Text;
                const message = lines + " lines, cover " + cover56;
                if (lines === 1) {
                    // centered in the tile
                    fuzzyCompare(title.y * 2 + title.height, tile.contentItem.height, 0.001, message);
                    continue;
                }
                const subtitle = tile.subtitleItem as Text;
                const threeLine = sourcePlaces(tile, data.vertical, false);
                fuzzyCompare(title.y, threeLine.titleY, 0.001, message);
                fuzzyCompare(subtitle.y, threeLine.subtitleY, 0.001, message);
                fuzzyCompare(tile.contentItem.height, threeLine.height, 0.001, message);
            }
        }
    }

    function test_oneAndThreeLinesKeepTheSourcesPlaces_data() {
        return test_twoLinesStayCentered_data();
    }

    function test_twoLineTitle_data() {
        return [
            {
                tag: "-2",
                vertical: -2
            },
            {
                tag: "0",
                vertical: 0
            }
        ];
    }

    // A title of two lines at most (titleMaximumLineCount with titleElide), with and without
    // native lines: the title is as high as its two lines, and the tile, the subtitle and
    // the centring follow them as they follow any title of two lines
    function test_twoLineTitle(data) {
        for (const nativeLineHeight of [false, true]) {
            for (const withSubtitle of [false, true]) {
                const stage = createStage(data.vertical, nativeLineHeight);
                const tile = stage.tile;
                if (nativeLineHeight && !tile.Theme.textTheme.bodyLarge.nativeLineHeight)
                    skip("native lines are not in effect here");
                tile.title = "A title that is much too long for one line of the tile, and too long for two lines of it as well, so it is cut at the end of the second";
                tile.titleElide = Text.ElideRight;
                tile.titleMaximumLineCount = 2;
                if (!withSubtitle)
                    tile.subtitle = "";
                const message = "native " + nativeLineHeight + ", subtitle " + withSubtitle;
                const title = tile.titleItem as Text;
                const content = tile.contentItem;
                compare(title.lineCount, 2, message);
                verify(title.truncated, message);
                fuzzyCompare(title.height, 2 * tile.Theme.textTheme.bodyLarge.pixelLineHeight, 0.001, message);
                if (!withSubtitle) {
                    const height = Math.max(56 + 4 * data.vertical, title.height + 2 * tile.minVerticalPadding);
                    fuzzyCompare(content.height, height, 0.001, message);
                    fuzzyCompare(title.y * 2 + title.height, content.height, 0.001, message);
                    continue;
                }
                const subtitle = tile.subtitleItem as Text;
                compare(subtitle.lineCount, 1, message);
                const expected = sourcePlaces(tile, data.vertical, nativeLineHeight);
                fuzzyCompare(title.y, expected.titleY, 0.001, message);
                fuzzyCompare(subtitle.y, expected.subtitleY, 0.001, message);
                fuzzyCompare(content.height, expected.height, 0.001, message);
                compare(tile.height, content.height, message);
                // apart and inside the tile
                verify(title.y + title.height <= subtitle.y + 0.001, message);
                verify(title.y >= 0 && subtitle.y + subtitle.height <= content.height + 0.001, message);
            }
        }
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
