// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The style's default text: in a window of this style, text without a style of its own has
// the theme's bodyMedium, as text below the source's Material has (material.dart:472). The
// window carries the font, so controls that are not ported yet and popups have it too.
TestCase {
    id: testCase

    component TestWindow: ApplicationWindow {
        property alias label: plainLabel
        property alias sizedLabel: labelWithSize
        property alias styledLabel: labelWithStyle
        property alias pointLabel: labelWithPointSize
        property alias linesLabel: labelWithLines
        property alias button: basicButton
        property alias sizedButton: buttonWithSize
        property alias popup: popupControl
        property alias popupLabel: labelInPopup
        property alias subtree: subtreeItem
        property alias subtreeLabel: labelInSubtree
        property alias stage: stageItem

        width: 300
        height: 300
        visible: true

        Column {
            Label {
                id: plainLabel

                text: "Plain"
            }

            Label {
                id: labelWithSize

                text: "Sized"
                font.pixelSize: 20
            }

            // a style of the text theme, set as a whole with its line height
            Label {
                id: labelWithStyle

                text: "Styled"
                font: Theme.textTheme.titleMedium.font
                lineHeight: Theme.textTheme.titleMedium.pixelLineHeight
            }

            Label {
                id: labelWithPointSize

                text: "Points"
                font.pointSize: 12
            }

            Label {
                id: labelWithLines

                text: "One\nTwo\nThree"
            }

            // not ported: Qt's Basic control
            Button {
                id: basicButton

                text: "Button"
            }

            Button {
                id: buttonWithSize

                text: "Button"
                font.pixelSize: 20
            }

            Item {
                id: subtreeItem

                width: 100
                height: 20

                Label {
                    id: labelInSubtree

                    text: "Subtree"
                }
            }
        }

        // where tests put labels of their own; grabbed as an image
        Item {
            id: stageItem

            x: 150
            width: 140
            height: 290
        }

        Popup {
            id: popupControl

            Label {
                id: labelInPopup

                text: "Popup"
            }
        }
    }

    // generated/color_scheme_defaults.g.dart:50 (light) and :102 (dark)
    readonly property color lightOnSurface: "#1d1b20"
    readonly property color darkOnSurface: "#e6e0e9"

    function createWindow(): TestWindow {
        return createTemporaryObject(windowComponent, testCase) as TestWindow;
    }

    // Two families this machine has, neither of them the system's own: what an app sets as
    // Theme.fontFamily. Fewer than two when the machine has too few fonts.
    function installedFamilies(): list<string> {
        const found = [];
        const families = Qt.fontFamilies();
        for (let i = 0; i < families.length && found.length < 2; ++i) {
            const family = families[i];
            if (family.startsWith(".") || family === Application.font.family)
                continue;
            found.push(family);
        }
        return found;
    }

    // The font of the item a control of the Basic style draws its text with, which is not a
    // type this file can name
    function drawnFont(control: var): font {
        return control.contentItem.font;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(Qt.colorEqual(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    function test_labelHasBodyMedium() {
        const window = createWindow();
        verify(window);
        const bodyMedium = window.Theme.textTheme.bodyMedium;
        // generated/typography_defaults_m3.g.dart:145-147
        compare(window.label.font.pixelSize, 14);
        compare(window.label.font.weight, Font.Normal);
        // the 0.25 of the style, and in the system font of iOS and macOS what takes its own
        // spacing away (tst_systemtracking.cpp)
        compare(bodyMedium.letterSpacing, 0.25);
        compare(window.label.font.letterSpacing, bodyMedium.font.letterSpacing);
        compare(window.label.font.family, bodyMedium.font.family);
        compare(window.label.font, bodyMedium.font);
    }

    // The bug this test was written for: the label kept the system's font.
    function test_labelFollowsTheFontFamilyOfTheWindow() {
        const families = installedFamilies();
        if (families.length < 2)
            skip("This machine has fewer than two font families besides the system's");
        const window = createWindow();
        const systemFamily = window.label.font.family;

        window.Theme.fontFamily = families[0];
        compare(window.label.font.family, families[0]);
        compare(window.label.font.pixelSize, 14);
        compare(window.label.font.weight, Font.Normal);
        compare(window.subtreeLabel.font.family, families[0]);
        // the family is in use, not only asked for
        compare(window.label.fontInfo.family, families[0]);

        window.Theme.fontFamily = families[1];
        compare(window.label.font.family, families[1]);
        compare(window.label.fontInfo.family, families[1]);

        window.Theme.fontFamily = undefined;
        compare(window.label.font.family, systemFamily);
        compare(window.label.font, window.Theme.textTheme.bodyMedium.font);
    }

    function test_labelFollowsThePlatformOfTheWindow() {
        const window = createWindow();
        window.Theme.platform = Theme.Android;
        // typography.dart:576
        compare(window.label.font.family, "Roboto");
        window.Theme.platform = Theme.Windows;
        // typography.dart:768
        compare(window.label.font.family, "Segoe UI");
        compare(window.button.font.family, "Segoe UI");
    }

    // The window's font is what the items below it inherit: Theme.fontFamily set further
    // down changes Theme.textTheme there, and not the font a label inherits.
    function test_fontFamilyBelowTheWindowDoesNotReachInheritedFonts() {
        const window = createWindow();
        window.Theme.platform = Theme.Android;
        window.subtree.Theme.fontFamily = "Family A";
        compare(window.subtree.Theme.textTheme.bodyMedium.font.family, "Family A");
        compare(window.subtreeLabel.Theme.textTheme.bodyMedium.font.family, "Family A");
        compare(window.subtreeLabel.font.family, "Roboto");
    }

    // A control merges its own font with the inherited one, attribute by attribute
    function test_ownAttributesKeepTheRest() {
        const window = createWindow();
        window.Theme.platform = Theme.Android;
        compare(window.sizedLabel.font.pixelSize, 20);
        compare(window.sizedLabel.font.family, "Roboto");
        compare(window.sizedLabel.font.letterSpacing, 0.25);
        compare(window.sizedLabel.font.weight, Font.Normal);

        window.Theme.fontFamily = "Family A";
        compare(window.sizedLabel.font.pixelSize, 20);
        compare(window.sizedLabel.font.family, "Family A");

        // a whole style of the theme replaces all four
        // generated/typography_defaults_m3.g.dart:85-87
        compare(window.styledLabel.font.pixelSize, 16);
        compare(window.styledLabel.font.weight, Font.Medium);
        // QFont keeps the spacing in 64ths of a pixel, cut off: 0.15 is 9/64 there
        compare(window.styledLabel.font.letterSpacing, 9 / 64);
        compare(window.styledLabel.font.family, "Family A");
    }

    function test_basicControlInheritsTheWindowFont() {
        const window = createWindow();
        window.Theme.platform = Theme.Android;
        compare(window.button.font.family, "Roboto");
        compare(window.button.font.pixelSize, 14);
        compare(window.button.font.weight, Font.Normal);
        compare(window.button.font.letterSpacing, 0.25);
        // the text item the Basic style draws with
        compare(drawnFont(window.button).family, "Roboto");
        compare(drawnFont(window.button).pixelSize, 14);

        window.Theme.fontFamily = "Family A";
        compare(window.button.font.family, "Family A");
        compare(drawnFont(window.button).family, "Family A");
        compare(window.sizedButton.font.family, "Family A");
        compare(window.sizedButton.font.pixelSize, 20);
    }

    // A popup inherits from its window, once it is open
    function test_popupLabelInheritsTheWindowFont() {
        const window = createWindow();
        window.Theme.platform = Theme.Android;
        window.Theme.fontFamily = "Family A";
        window.popup.open();
        compare(window.popup.font.family, "Family A");
        compare(window.popup.font.pixelSize, 14);
        compare(window.popupLabel.font.family, "Family A");
        compare(window.popupLabel.font.pixelSize, 14);
        compare(window.popupLabel.font.letterSpacing, 0.25);

        window.Theme.fontFamily = "Family B";
        compare(window.popupLabel.font.family, "Family B");
        window.Theme.fontFamily = undefined;
        compare(window.popupLabel.font.family, "Roboto");
        window.popup.close();
    }

    function test_labelColorIsOnSurface() {
        const window = createWindow();
        window.Theme.brightness = Theme.Light;
        compareColor(window.label.color, lightOnSurface, "light");
        window.Theme.brightness = Theme.Dark;
        compareColor(window.label.color, darkOnSurface, "dark");
        compareColor(window.subtreeLabel.color, darkOnSurface, "dark, further down");

        // set further down, where the label reads its own Theme
        window.subtree.Theme.brightness = Theme.Light;
        compareColor(window.subtreeLabel.color, lightOnSurface, "light below a dark window");
        compareColor(window.label.color, darkOnSurface, "the window stays dark");

        window.popup.open();
        compareColor(window.popupLabel.color, darkOnSurface, "popup");
        window.popup.close();
    }

    // Text below the source's Material has the line height of bodyMedium, 1.43 times the
    // font size (typography_defaults_m3.g.dart:145, :148), which the source's paragraph
    // layout rounds to whole pixels (Skia: modules/skparagraph/src/Run.h:483-485): 20.02
    // is 20.
    function test_lineHeightIsBodyMediums() {
        const window = createWindow();
        compare(window.label.lineHeightMode, Text.FixedHeight);
        compare(window.label.lineHeight, 20);
        compare(window.label.implicitHeight, 20);
        // and every further line adds the same
        compare(window.linesLabel.lineCount, 3);
        compare(window.linesLabel.implicitHeight, 60);

        // whatever the family
        window.Theme.platform = Theme.Android;
        compare(window.label.implicitHeight, 20);
        compare(window.linesLabel.implicitHeight, 60);
    }

    // A label that sets its own size keeps the multiple, as a TextStyle with a fontSize
    // only keeps the inherited height in the source: 20 * 1.43 = 28.6, rounded
    function test_lineHeightFollowsTheLabelsOwnSize() {
        const window = createWindow();
        compare(window.sizedLabel.lineHeightMode, Text.FixedHeight);
        compare(window.sizedLabel.lineHeight, 29);
        compare(window.sizedLabel.implicitHeight, 29);
    }

    function test_lineHeightOfAStyleIsSetBesideItsFont() {
        const window = createWindow();
        // generated/typography_defaults_m3.g.dart:85, :88
        compare(window.styledLabel.lineHeightMode, Text.FixedHeight);
        compare(window.styledLabel.lineHeight, 24);
        compare(window.styledLabel.implicitHeight, 24);
    }

    // At a text scale the source's line is the multiple of the scaled size before it is
    // rounded (flutter 3.47.9: painting/text_style.dart:1349, :1419-1420): bodyMedium at 1.1
    // has a font of 15 (15.4) and a line of 22 (15.4 * 1.43 = 22.02), not 21 (15 * 1.43).
    // A size of the label's own keeps the multiple of that size.
    function test_lineHeightAtATextScale() {
        const window = createWindow();
        window.Theme.textScale = 1.1;
        compare(window.label.font.pixelSize, 15);
        compare(window.label.lineHeight, 22);
        compare(window.label.implicitHeight, 22);
        compare(window.sizedLabel.lineHeight, 29);
        window.Theme.textScale = 1;
        compare(window.label.lineHeight, 20);
    }

    // A size in points: QML gives its size in pixels too
    function test_lineHeightWithAPointSize() {
        const window = createWindow();
        verify(window.pointLabel.font.pixelSize > 0);
        compare(window.pointLabel.lineHeightMode, Text.FixedHeight);
        compare(window.pointLabel.lineHeight, Math.round(window.pointLabel.font.pixelSize * 1.43));
    }

    // The system's family and one more, with a style each row: the name of the style and
    // the height of its line in whole pixels (tst_textleading.cpp has all fifteen)
    function leadingRows(): list<var> {
        const styles = [["bodyMedium", 20], ["titleMedium", 24], ["labelSmall", 16], ["headlineSmall", 32], ["displaySmall", 44], ["displayMedium", 52], ["displayLarge", 64]];
        const families = [""].concat(installedFamilies().slice(0, 1));
        const rows = [];
        for (const family of families) {
            for (const style of styles) {
                rows.push({
                    "tag": style[0] + (family === "" ? ", system" : ", " + family),
                    "family": family,
                    "style": style[0],
                    "lineHeight": style[1]
                });
            }
        }
        return rows;
    }

    function createStyled(window: TestWindow, data: var, text: string): Label {
        if (data.family !== "")
            window.Theme.fontFamily = data.family;
        return createTemporaryObject(styledComponent, window.stage, {
            "themeStyle": window.Theme.textTheme[data.style],
            "text": text
        }) as Label;
    }

    // Where the source has the baseline of a line: the font's ascent below the top of the
    // line, moved down by half of what the line has beyond the font's ascent and descent,
    // or up by half of what it lacks (Skia: modules/skparagraph/src/Run.cpp:71-76,
    // Run.h:499-500)
    function sourceBaseline(label: Label): real {
        metrics.font = label.font;
        return (label.lineHeight - (metrics.ascent + metrics.descent)) / 2 + metrics.ascent;
    }

    function test_baselineIsTheSources_data(): list<var> {
        return leadingRows();
    }

    function test_baselineIsTheSources(data) {
        const window = createWindow();
        const label = createStyled(window, data, "Hxg");
        verify(label);
        compare(label.lineHeight, data.lineHeight);
        // the box is the line, whatever the font's own height
        compare(label.implicitHeight, data.lineHeight);
        compare(label.height, data.lineHeight);
        fuzzyCompare(label.baselineOffset, sourceBaseline(label), 0.25);

        // further lines add a line each and leave the first where it is
        label.text = "Hxg\nHxg\nHxg";
        compare(label.lineCount, 3);
        compare(label.implicitHeight, 3 * data.lineHeight);
        fuzzyCompare(label.baselineOffset, sourceBaseline(label), 0.25);
    }

    // The lowest row with ink between two heights of an item, as a distance from the top
    // of the item. The image has the device's pixels, and is opaque or not by the platform:
    // ink is what differs from the corner.
    function inkBottom(image: var, scale: real, from: real, to: real): real {
        // what lies behind the text, at a corner where none is
        const paper = image.red(0, 0);
        for (let y = Math.min(image.height, Math.round(to * scale)) - 1; y >= Math.round(from * scale); --y) {
            for (let x = 0; x < image.width; ++x) {
                if (Math.abs(image.red(x, y) - paper) > 96)
                    return (y + 1) / scale;
            }
        }
        return -1;
    }

    function test_glyphsStandOnTheBaseline_data(): list<var> {
        return leadingRows();
    }

    // What is drawn, not only what the item reports: an H stands on its baseline
    function test_glyphsStandOnTheBaseline(data) {
        const window = createWindow();
        const label = createStyled(window, data, "H\nH");
        verify(label);
        // the label lies 40 below the top of what is grabbed: a line lower than its font
        // draws above its box
        label.y = 40;
        waitForRendering(window.stage);
        const image = grabImage(window.stage);
        const scale = image.width / window.stage.width;
        const tolerance = 1 / scale + 0.25;
        const lineHeight = data.lineHeight;
        const baseline = sourceBaseline(label);

        // The lowest ink of a line is its baseline; a fifth of a line further down the next
        // line's letter has not begun.
        const first = inkBottom(image, scale, 40 + baseline - lineHeight / 2, 40 + baseline + lineHeight / 5);
        const second = inkBottom(image, scale, 40 + baseline + lineHeight / 5, 40 + baseline + lineHeight * 6 / 5);
        verify(first > 0 && second > 0, "ink: " + first + ", " + second);
        fuzzyCompare(first, 40 + baseline, tolerance);
        fuzzyCompare(first, 40 + label.baselineOffset, tolerance);
        // the second line stands one line below the first
        fuzzyCompare(second - first, lineHeight, 1 / scale);
    }

    // In an item higher than its text, the box of the text is what is aligned, and the
    // glyphs stand in it as at the top
    function test_alignedGlyphsStandOnTheBaseline_data(): list<var> {
        const rows = [];
        for (const row of leadingRows()) {
            for (const alignment of [["center", Text.AlignVCenter, 0.5], ["bottom", Text.AlignBottom, 1]]) {
                rows.push({
                    "tag": row.tag + ", " + alignment[0],
                    "family": row.family,
                    "style": row.style,
                    "lineHeight": row.lineHeight,
                    "alignment": alignment[1],
                    "part": alignment[2]
                });
            }
        }
        return rows;
    }

    function test_alignedGlyphsStandOnTheBaseline(data) {
        const window = createWindow();
        const label = createStyled(window, data, "H");
        verify(label);
        label.y = 40;
        label.height = 150;
        label.verticalAlignment = data.alignment;
        waitForRendering(window.stage);
        const image = grabImage(window.stage);
        const scale = image.width / window.stage.width;
        const expected = 40 + data.part * (150 - data.lineHeight) + sourceBaseline(label);
        const ink = inkBottom(image, scale, 0, window.stage.height);
        fuzzyCompare(ink, expected, 1 / scale + 0.25);
        // and it stays one line as an item
        compare(label.implicitHeight, data.lineHeight);
    }

    // An app's padding lies around the line
    function test_paddingOfTheAppIsKept() {
        const window = createWindow();
        const plain = createStyled(window, {
            "family": "",
            "style": "bodyMedium"
        }, "Hxg");
        const padded = createTemporaryObject(styledComponent, window.stage, {
            "themeStyle": window.Theme.textTheme.bodyMedium,
            "text": "Hxg",
            "padding": 8
        }) as Label;
        verify(padded);
        compare(padded.implicitHeight, 20 + 16);
        fuzzyCompare(padded.baselineOffset, plain.baselineOffset + 8, 0.0001);
        compare(padded.leftPadding, 8);
        compare(padded.rightPadding, 8);
    }

    // Qt's own line height has no box to stand in
    function test_proportionalLineHeightHasNoShift() {
        const window = createWindow();
        const label = createStyled(window, {
            "family": "",
            "style": "bodyMedium"
        }, "Hxg");
        label.lineHeightMode = Text.ProportionalHeight;
        label.lineHeight = 1;
        compare(label.topPadding, 0);
        compare(label.bottomPadding, 0);
        metrics.font = label.font;
        fuzzyCompare(label.baselineOffset, metrics.ascent, 0.0001);
    }

    name: "Label"

    Component {
        id: windowComponent

        TestWindow {}
    }

    // a style of the text theme, set as a whole with its line height
    Component {
        id: styledComponent

        Label {
            required property textStyle themeStyle

            font: themeStyle.font
            lineHeight: themeStyle.pixelLineHeight
        }
    }

    FontMetrics {
        id: metrics
    }
}
