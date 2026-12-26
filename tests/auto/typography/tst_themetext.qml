// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Theme.textTheme: the text theme in effect for an item, from the platform, the font
// family and the colors it has or inherits.
TestCase {
    id: testCase

    component Tree: Item {
        property alias child: childItem
        property alias grandchild: grandchildItem
        // bindings, as a control has them: they have to follow every change
        readonly property font boundFont: grandchildItem.Theme.textTheme.bodyMedium.font
        readonly property color boundColor: grandchildItem.Theme.textTheme.bodyMedium.color

        Item {
            id: childItem

            Item {
                id: grandchildItem
            }
        }
    }

    // generated/color_scheme_defaults.g.dart:50 (light) and :102 (dark)
    readonly property color lightOnSurface: "#1d1b20"
    readonly property color darkOnSurface: "#e6e0e9"
    // from tests/auto/color/data/seed_schemes.csv: tonalSpot, contrast level 0.0, dark
    readonly property color seed: "#4285f4"

    function createTree(): Tree {
        return createTemporaryObject(treeComponent, testCase) as Tree;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(Qt.colorEqual(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    function cleanup() {
        themeSpy.target = null;
    }

    function test_stylesOfTheSource() {
        const tree = createTree();
        verify(tree);
        const theme = tree.Theme.textTheme;

        // generated/typography_defaults_m3.g.dart:15-18
        compare(theme.displayLarge.fontSize, 57);
        compare(theme.displayLarge.fontWeight, 400);
        compare(theme.displayLarge.letterSpacing, -0.25);
        compare(theme.displayLarge.lineHeight, 1.12);
        // :85-88
        compare(theme.titleMedium.fontSize, 16);
        compare(theme.titleMedium.fontWeight, 500);
        compare(theme.titleMedium.letterSpacing, 0.15);
        compare(theme.titleMedium.lineHeight, 1.5);
        // :145-148
        compare(theme.bodyMedium.fontSize, 14);
        compare(theme.bodyMedium.fontWeight, 400);
        compare(theme.bodyMedium.letterSpacing, 0.25);
        compare(theme.bodyMedium.lineHeight, 1.43);
        // :125-128
        compare(theme.labelSmall.fontSize, 11);
        compare(theme.labelSmall.fontWeight, 500);
        compare(theme.labelSmall.letterSpacing, 0.5);
        compare(theme.labelSmall.lineHeight, 1.45);

        // the font of a style carries its numbers
        compare(theme.bodyMedium.font.pixelSize, 14);
        compare(theme.bodyMedium.font.weight, Font.Normal);
        // on iOS and macOS without the spacing of the system font (tst_systemtracking.cpp)
        if (Qt.platform.os !== "osx" && Qt.platform.os !== "ios")
            compare(theme.bodyMedium.font.letterSpacing, 0.25);
        compare(theme.titleMedium.font.pixelSize, 16);
        compare(theme.titleMedium.font.weight, Font.Medium);
        compare(theme.displayLarge.font.pixelSize, 57);
    }

    function test_copyWith() {
        const tree = createTree();
        const style = tree.Theme.textTheme.headlineSmall.copyWith(40, Font.Bold);
        compare(style.fontSize, 40);
        compare(style.font.pixelSize, 40);
        compare(style.font.weight, Font.Bold);
        compare(tree.Theme.textTheme.headlineSmall.copyWith(40).font.weight, Font.Normal);
        compare(tree.Theme.textTheme.bodyMedium.copyWith(40, Font.Bold).letterSpacing, 0.25);
        compare(tree.Theme.textTheme.bodyMedium.copyWith(40, Font.Bold, 0).letterSpacing, 0);
    }

    function test_fifteenStyles() {
        const tree = createTree();
        const theme = tree.Theme.textTheme;
        // text_theme.dart:191-279, with the sizes of typography_defaults_m3.g.dart
        const sizes = {
            "displayLarge": 57,
            "displayMedium": 45,
            "displaySmall": 36,
            "headlineLarge": 32,
            "headlineMedium": 28,
            "headlineSmall": 24,
            "titleLarge": 22,
            "titleMedium": 16,
            "titleSmall": 14,
            "bodyLarge": 16,
            "bodyMedium": 14,
            "bodySmall": 12,
            "labelLarge": 14,
            "labelMedium": 12,
            "labelSmall": 11
        };
        for (const name in sizes) {
            verify(theme[name] !== undefined, name);
            compare(theme[name].fontSize, sizes[name], name);
            compare(theme[name].font.pixelSize, sizes[name], name);
        }
    }

    // The emphasized styles of Material 3 Expressive stand beside the fifteen, in both
    // levels: the weights of generated/typography_defaults_m3e.g.dart, everything else as
    // the baseline style has it
    function test_emphasizedStyles_data(): list<var> {
        return [
            {
                "tag": "Material 3",
                "variant": Theme.Material3
            },
            {
                "tag": "Material 3 Expressive",
                "variant": Theme.Material3Expressive
            }
        ];
    }

    function test_emphasizedStyles(data) {
        const tree = createTree();
        tree.Theme.styleVariant = data.variant;
        const theme = tree.Theme.textTheme;
        // fontWeight of each emphasized style, in the order of the file: lines 166, 176,
        // and so on in steps of ten to 306
        const weights = {
            "displayLarge": 500,
            "displayMedium": 500,
            "displaySmall": 500,
            "headlineLarge": 500,
            "headlineMedium": 500,
            "headlineSmall": 500,
            "titleLarge": 500,
            "titleMedium": 700,
            "titleSmall": 700,
            "labelLarge": 700,
            "labelMedium": 700,
            "labelSmall": 700,
            "bodyLarge": 500,
            "bodyMedium": 500,
            "bodySmall": 500
        };
        for (const name in weights) {
            const emphasized = theme[name + "Emphasized"];
            const baseline = theme[name];
            verify(emphasized !== undefined, name);
            compare(emphasized.fontWeight, weights[name], name);
            compare(emphasized.font.weight, weights[name], name);
            compare(emphasized.fontSize, baseline.fontSize, name);
            compare(emphasized.font.pixelSize, baseline.font.pixelSize, name);
            compare(emphasized.letterSpacing, baseline.letterSpacing, name);
            compare(emphasized.lineHeight, baseline.lineHeight, name);
            compare(emphasized.pixelLineHeight, baseline.pixelLineHeight, name);
            compare(emphasized.font.family, baseline.font.family, name);
            verify(Qt.colorEqual(emphasized.color, baseline.color), name);
            // the baseline styles are those of Material 3 in both levels
            // (text_theme.dart:126-129)
            verify(baseline.fontWeight < emphasized.fontWeight, name);
        }
        // they follow the theme as the others do
        tree.Theme.fontFamily = "Family A";
        compare(tree.Theme.textTheme.titleMediumEmphasized.font.family, "Family A");
        tree.Theme.textScale = 2;
        compare(tree.Theme.textTheme.titleMediumEmphasized.font.pixelSize, 32);
        compare(tree.Theme.textTheme.titleMediumEmphasized.fontSize, 16);
    }

    function test_followsPlatform() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        // typography.dart:576
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Roboto");
        compare(tree.Theme.textTheme.displayLarge.font.family, "Roboto");

        tree.Theme.platform = Theme.Windows;
        // typography.dart:768
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Segoe UI");
        compare(tree.Theme.textTheme.displayLarge.font.family, "Segoe UI");

        tree.Theme.platform = Theme.Linux;
        // typography.dart:971
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Roboto");

        // the source's names of the system font, typography.dart:1237 and :1391
        tree.Theme.platform = Theme.IOS;
        compare(tree.Theme.textTheme.bodyMedium.font.family, Application.font.family);
        tree.Theme.platform = Theme.MacOS;
        compare(tree.Theme.textTheme.bodyMedium.font.family, Application.font.family);
    }

    function test_fontFamilySetAndReset() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;

        tree.Theme.fontFamily = "Family A";
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Family A");
        compare(tree.Theme.textTheme.displayLarge.font.family, "Family A");
        compare(tree.Theme.textTheme.labelSmall.font.family, "Family A");
        // and the rest of the style stays
        compare(tree.Theme.textTheme.bodyMedium.font.pixelSize, 14);
        compare(tree.Theme.textTheme.bodyMedium.lineHeight, 1.43);

        tree.Theme.fontFamily = "Family B";
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Family B");

        tree.Theme.fontFamily = undefined;
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Roboto");
        compare(tree.Theme.textTheme.displayLarge.font.family, "Roboto");

        // the empty family is none
        tree.Theme.fontFamily = "Family A";
        tree.Theme.fontFamily = "";
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Roboto");
    }

    function test_colorFollowsBrightnessAndSeed() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        compareColor(tree.Theme.textTheme.bodyMedium.color, lightOnSurface, "light");
        compareColor(tree.Theme.textTheme.displayLarge.color, lightOnSurface, "light display");

        tree.Theme.brightness = Theme.Dark;
        compareColor(tree.Theme.textTheme.bodyMedium.color, darkOnSurface, "dark");
        compareColor(tree.Theme.textTheme.labelSmall.color, darkOnSurface, "dark label");

        tree.Theme.colorSchemeSeed = seed;
        compareColor(tree.Theme.textTheme.bodyMedium.color, tree.Theme.colorScheme.onSurface, "seed");
        verify(!Qt.colorEqual(tree.Theme.textTheme.bodyMedium.color, darkOnSurface));

        tree.Theme.colorSchemeSeed = undefined;
        compareColor(tree.Theme.textTheme.bodyMedium.color, darkOnSurface, "after the reset");
    }

    function test_childrenInherit() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        tree.Theme.brightness = Theme.Dark;
        tree.Theme.fontFamily = "Family A";
        compare(tree.child.Theme.textTheme.bodyMedium.font.family, "Family A");
        compare(tree.grandchild.Theme.textTheme.bodyMedium.font.family, "Family A");
        compare(tree.boundFont.family, "Family A");
        compareColor(tree.boundColor, darkOnSurface, "binding");

        // a value set further down wins from there on
        tree.child.Theme.fontFamily = "Family B";
        tree.child.Theme.brightness = Theme.Light;
        compare(tree.Theme.textTheme.bodyMedium.font.family, "Family A");
        compare(tree.grandchild.Theme.textTheme.bodyMedium.font.family, "Family B");
        compare(tree.boundFont.family, "Family B");
        compareColor(tree.boundColor, lightOnSurface, "binding below the child");

        tree.child.Theme.fontFamily = undefined;
        compare(tree.boundFont.family, "Family A");
        tree.Theme.fontFamily = undefined;
        compare(tree.boundFont.family, "Roboto");
        tree.Theme.platform = Theme.Windows;
        compare(tree.boundFont.family, "Segoe UI");
        compare(tree.boundFont.pixelSize, 14);
    }

    function test_changeSignalFiresOncePerChange() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        tree.Theme.brightness = Theme.Light;
        // attach the grandchild's object before anything changes
        compare(tree.grandchild.Theme.textTheme.bodyMedium.font.family, "Roboto");
        themeSpy.target = tree.grandchild.Theme;
        themeSpy.clear();

        tree.Theme.fontFamily = "Family A";
        compare(themeSpy.count, 1);
        tree.Theme.fontFamily = "Family A";
        compare(themeSpy.count, 1);

        tree.Theme.platform = Theme.Windows;
        // the family of the theme hides the platform's
        compare(themeSpy.count, 1);
        tree.Theme.fontFamily = undefined;
        compare(themeSpy.count, 2);

        tree.Theme.brightness = Theme.Dark;
        compare(themeSpy.count, 3);
        tree.Theme.colorSchemeSeed = seed;
        compare(themeSpy.count, 4);

        // Android and Fuchsia have the same text theme
        tree.Theme.platform = Theme.Android;
        compare(themeSpy.count, 5);
        tree.Theme.platform = Theme.Fuchsia;
        compare(themeSpy.count, 5);
    }

    function test_sameInputsGiveEqualThemes() {
        const first = createTree();
        const second = createTree();
        first.Theme.platform = Theme.Android;
        second.Theme.platform = Theme.Android;
        first.Theme.brightness = Theme.Dark;
        second.Theme.brightness = Theme.Dark;
        verify(first.Theme.textTheme === second.Theme.textTheme);
        verify(first.Theme.textTheme.bodyMedium === second.Theme.textTheme.bodyMedium);
        second.Theme.fontFamily = "Family A";
        verify(first.Theme.textTheme !== second.Theme.textTheme);
    }

    // Theme.textScale scales the text theme: the font size the source keeps, the font and the
    // line what is drawn (flutter 3.47.9: painting/text_style.dart:1346-1350, :1419); the
    // letter spacing stays (tst_texttheme.cpp has the numbers of every case)
    function test_textScale() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        compare(tree.Theme.textTheme.bodyMedium.textScale, 1);
        themeSpy.target = tree.grandchild.Theme;
        themeSpy.clear();

        tree.Theme.textScale = 1.3;
        compare(themeSpy.count, 1);
        const theme = tree.grandchild.Theme.textTheme;
        compare(theme.bodyMedium.textScale, 1.3);
        compare(theme.bodyMedium.fontSize, 14);
        compare(theme.bodyMedium.letterSpacing, 0.25);
        compare(theme.bodyMedium.font.pixelSize, 18);
        compare(theme.bodyMedium.pixelLineHeight, 26);
        compare(theme.titleLarge.font.pixelSize, 29);
        compare(theme.titleLarge.pixelLineHeight, 36);
        compare(tree.boundFont.pixelSize, 18);

        tree.Theme.textScale = 0.82;
        compare(themeSpy.count, 2);
        compare(tree.boundFont.pixelSize, 11);
        compare(tree.grandchild.Theme.textTheme.displayLarge.font.pixelSize, 47);
        compare(tree.grandchild.Theme.textTheme.displayLarge.pixelLineHeight, 52);

        // a copy keeps the scale; the size it takes is the source's
        const copy = tree.grandchild.Theme.textTheme.bodyLarge.copyWith(40, Font.Bold);
        compare(copy.textScale, 0.82);
        compare(copy.fontSize, 40);
        compare(copy.font.pixelSize, 33);

        tree.Theme.textScale = undefined;
        compare(themeSpy.count, 3);
        compare(tree.boundFont.pixelSize, 14);
        compare(tree.grandchild.Theme.textTheme.bodyMedium.pixelLineHeight, 20);
    }

    // TextScaler.clamp (flutter 3.47.9: painting/text_scaler.dart:91-100), as a control with
    // a largest scale asks for it
    function test_clampTextScale() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        tree.Theme.textScale = 2;
        const clamped = tree.Theme.textTheme.titleLarge.clampTextScale(1.3);
        compare(clamped.textScale, 1.3);
        compare(clamped.font.pixelSize, 29);
        compare(clamped.pixelLineHeight, 36);
        compare(tree.Theme.textTheme.titleLarge.clampTextScale(1.5, 3).textScale, 2);
        tree.Theme.textScale = 1;
        compare(tree.Theme.textTheme.titleLarge.clampTextScale(1.3).textScale, 1);
        compare(tree.Theme.textTheme.titleLarge.clampTextScale(1.2, 1.3).font.pixelSize, 26);
    }

    name: "ThemeText"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: treeComponent

        Tree {}
    }

    SignalSpy {
        id: themeSpy

        signalName: "textThemeChanged"
    }
}
