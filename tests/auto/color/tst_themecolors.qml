// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Theme.colorScheme: the scheme in effect for an item, from the brightness and the seed
// color it has or inherits.
TestCase {
    id: testCase

    component Tree: Item {
        property alias child: childItem
        property alias grandchild: grandchildItem
        // a binding, as a control has one: it has to follow every change
        readonly property color boundPrimary: grandchildItem.Theme.colorScheme.primary

        Item {
            id: childItem

            Item {
                id: grandchildItem
            }
        }
    }

    // Baseline: color_scheme_defaults.g.dart, primary :12 (light) and :64 (dark), surface
    // :42 and :94. From a seed: tests/auto/color/data/seed_schemes.csv, the lines of the
    // variant tonalSpot at the contrast level 0.0.
    readonly property color baselineLightPrimary: "#6750a4"
    readonly property color baselineLightSurface: "#fef7ff"
    readonly property color baselineDarkPrimary: "#d0bcff"
    readonly property color baselineDarkSurface: "#141218"
    readonly property color seed: "#4285f4"
    readonly property color seedLightPrimary: "#445e91"
    readonly property color seedLightSurface: "#f9f9ff"
    readonly property color seedDarkPrimary: "#adc6ff"
    readonly property color seedDarkSurface: "#111318"

    function createTree(): Tree {
        return createTemporaryObject(treeComponent, testCase) as Tree;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(Qt.colorEqual(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    function cleanup() {
        schemeSpy.target = null;
        variantSpy.target = null;
        Application.styleHints.colorScheme = Qt.ColorScheme.Unknown;
    }

    function test_baselineFollowsBrightness() {
        const tree = createTree();
        verify(tree);
        tree.Theme.brightness = Theme.Light;
        compareColor(tree.Theme.colorScheme.primary, baselineLightPrimary, "light primary");
        compareColor(tree.Theme.colorScheme.surface, baselineLightSurface, "light surface");
        compare(tree.Theme.colorScheme.brightness, Theme.Light);

        tree.Theme.brightness = Theme.Dark;
        compareColor(tree.Theme.colorScheme.primary, baselineDarkPrimary, "dark primary");
        compareColor(tree.Theme.colorScheme.surface, baselineDarkSurface, "dark surface");
        compare(tree.Theme.colorScheme.brightness, Theme.Dark);
    }

    function test_systemBrightnessIsResolved() {
        const tree = createTree();
        compare(tree.Theme.brightness, Theme.System);
        compare(tree.Theme.colorScheme.brightness, tree.Theme.dark ? Theme.Dark : Theme.Light);

        Application.styleHints.colorScheme = Qt.ColorScheme.Dark;
        if (Application.styleHints.colorScheme !== Qt.ColorScheme.Dark)
            skip("This platform does not let a program set its color scheme");
        compare(tree.Theme.colorScheme.brightness, Theme.Dark);
        compareColor(tree.Theme.colorScheme.surface, baselineDarkSurface, "system dark");

        Application.styleHints.colorScheme = Qt.ColorScheme.Light;
        compare(tree.Theme.colorScheme.brightness, Theme.Light);
        compareColor(tree.Theme.colorScheme.surface, baselineLightSurface, "system light");
    }

    function test_seedSetAndReset() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;

        tree.Theme.colorSchemeSeed = seed;
        compareColor(tree.Theme.colorScheme.primary, seedLightPrimary, "seed light primary");
        compareColor(tree.Theme.colorScheme.surface, seedLightSurface, "seed light surface");
        compare(tree.Theme.colorScheme.brightness, Theme.Light);

        tree.Theme.brightness = Theme.Dark;
        compareColor(tree.Theme.colorScheme.primary, seedDarkPrimary, "seed dark primary");
        compareColor(tree.Theme.colorScheme.surface, seedDarkSurface, "seed dark surface");
        compare(tree.Theme.colorScheme.brightness, Theme.Dark);

        tree.Theme.colorSchemeSeed = undefined;
        compareColor(tree.Theme.colorScheme.primary, baselineDarkPrimary, "after the reset");
        compareColor(tree.Theme.colorScheme.surface, baselineDarkSurface, "after the reset");
    }

    function test_childrenInherit() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Dark;
        tree.Theme.colorSchemeSeed = seed;
        compareColor(tree.child.Theme.colorScheme.primary, seedDarkPrimary, "child");
        compareColor(tree.grandchild.Theme.colorScheme.primary, seedDarkPrimary, "grandchild");
        compareColor(tree.boundPrimary, seedDarkPrimary, "binding");

        // a value set further down wins from there on
        tree.child.Theme.brightness = Theme.Light;
        compareColor(tree.Theme.colorScheme.primary, seedDarkPrimary, "parent");
        compareColor(tree.grandchild.Theme.colorScheme.primary, seedLightPrimary, "grandchild");
        compareColor(tree.boundPrimary, seedLightPrimary, "binding");

        tree.child.Theme.colorSchemeSeed = undefined;
        tree.Theme.colorSchemeSeed = undefined;
        compareColor(tree.grandchild.Theme.colorScheme.primary, baselineLightPrimary, "reset");
        compareColor(tree.boundPrimary, baselineLightPrimary, "binding after the reset");
    }

    function test_changeSignalFiresOncePerChange() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        // attach the grandchild's object before anything changes
        compareColor(tree.grandchild.Theme.colorScheme.primary, baselineLightPrimary, "start");
        schemeSpy.target = tree.grandchild.Theme;
        schemeSpy.clear();

        tree.Theme.brightness = Theme.Dark;
        compare(schemeSpy.count, 1);
        tree.Theme.brightness = Theme.Dark;
        compare(schemeSpy.count, 1);

        tree.Theme.colorSchemeSeed = seed;
        compare(schemeSpy.count, 2);
        tree.Theme.colorSchemeSeed = seed;
        compare(schemeSpy.count, 2);

        tree.Theme.colorSchemeSeed = undefined;
        compare(schemeSpy.count, 3);

        // inputs that do not go into the color scheme
        tree.Theme.platform = Theme.Fuchsia;
        tree.Theme.fontFamily = "Family A";
        compare(schemeSpy.count, 3);

        // set to what is already in effect: the scheme stays the same
        tree.grandchild.Theme.brightness = Theme.Dark;
        compare(schemeSpy.count, 3);
    }

    function test_sameInputsGiveEqualSchemes() {
        const first = createTree();
        const second = createTree();
        first.Theme.brightness = Theme.Dark;
        second.Theme.brightness = Theme.Dark;
        first.Theme.colorSchemeSeed = seed;
        second.Theme.colorSchemeSeed = seed;
        verify(first.Theme.colorScheme === second.Theme.colorScheme);
        second.Theme.brightness = Theme.Light;
        verify(first.Theme.colorScheme !== second.Theme.colorScheme);
    }

    // Every variant gives the scheme that the reference has for it, so that no enumerator of
    // Theme stands for another one's scheme. tests/auto/color/data/seed_schemes.csv, the seed
    // FF4285F4 at the contrast level 0.0: primary and primaryContainer of the light schemes and
    // primary of the dark ones.
    function test_variantOfTheSeedsScheme_data(): var {
        return [
            {
                tag: "tonalSpot",
                variant: Theme.TonalSpot,
                primary: "#445e91",
                container: "#d8e2ff",
                dark: "#adc6ff"
            },
            {
                tag: "fidelity",
                variant: Theme.Fidelity,
                primary: "#0058bd",
                container: "#2771df",
                dark: "#adc6ff"
            },
            {
                tag: "monochrome",
                variant: Theme.Monochrome,
                primary: "#000000",
                container: "#3b3b3b",
                dark: "#ffffff"
            },
            {
                tag: "neutral",
                variant: Theme.Neutral,
                primary: "#595e6c",
                container: "#dee2f2",
                dark: "#c2c6d6"
            },
            {
                tag: "vibrant",
                variant: Theme.Vibrant,
                primary: "#005ac1",
                container: "#d8e2ff",
                dark: "#adc6ff"
            },
            {
                tag: "expressive",
                variant: Theme.Expressive,
                primary: "#356a35",
                container: "#b6f2af",
                dark: "#9bd595"
            },
            {
                tag: "content",
                variant: Theme.Content,
                primary: "#0058bd",
                container: "#2771df",
                dark: "#adc6ff"
            },
            {
                tag: "rainbow",
                variant: Theme.Rainbow,
                primary: "#315da8",
                container: "#d8e2ff",
                dark: "#adc6ff"
            },
            {
                tag: "fruitSalad",
                variant: Theme.FruitSalad,
                primary: "#006879",
                container: "#aaedff",
                dark: "#54d6f3"
            }
        ];
    }

    function test_variantOfTheSeedsScheme(data: var) {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        tree.Theme.colorSchemeSeed = seed;
        tree.Theme.colorSchemeVariant = data.variant;
        compare(tree.Theme.colorSchemeVariant, data.variant);
        compareColor(tree.Theme.colorScheme.primary, data.primary, "light primary");
        compareColor(tree.Theme.colorScheme.primaryContainer, data.container, "light container");
        tree.Theme.brightness = Theme.Dark;
        compareColor(tree.Theme.colorScheme.primary, data.dark, "dark primary");
    }

    function test_variantIsTonalSpotByDefault() {
        const tree = createTree();
        compare(tree.Theme.colorSchemeVariant, Theme.TonalSpot);
        compare(tree.grandchild.Theme.colorSchemeVariant, Theme.TonalSpot);
    }

    function test_variantIsInheritedAndReset() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        tree.Theme.colorSchemeSeed = seed;
        tree.Theme.colorSchemeVariant = Theme.Rainbow;
        compare(tree.grandchild.Theme.colorSchemeVariant, Theme.Rainbow);
        compareColor(tree.boundPrimary, "#315da8", "inherited");

        // a value set further down wins from there on
        tree.child.Theme.colorSchemeVariant = Theme.Monochrome;
        compareColor(tree.Theme.colorScheme.primary, "#315da8", "parent");
        compareColor(tree.boundPrimary, "#000000", "grandchild");

        tree.child.Theme.colorSchemeVariant = undefined;
        compare(tree.child.Theme.colorSchemeVariant, Theme.Rainbow);
        compareColor(tree.boundPrimary, "#315da8", "child reset");
        tree.Theme.colorSchemeVariant = undefined;
        compare(tree.grandchild.Theme.colorSchemeVariant, Theme.TonalSpot);
        compareColor(tree.boundPrimary, seedLightPrimary, "parent reset");
    }

    function test_variantChangeSignals() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        variantSpy.target = tree.grandchild.Theme;
        schemeSpy.target = tree.grandchild.Theme;
        variantSpy.clear();
        schemeSpy.clear();

        // without a seed the variant is told, and the baseline scheme stays
        tree.Theme.colorSchemeVariant = Theme.Rainbow;
        compare(variantSpy.count, 1);
        compare(schemeSpy.count, 0);
        compareColor(tree.boundPrimary, baselineLightPrimary, "no seed");
        tree.Theme.colorSchemeVariant = Theme.Rainbow;
        compare(variantSpy.count, 1);

        tree.Theme.colorSchemeSeed = seed;
        compare(schemeSpy.count, 1);
        tree.Theme.colorSchemeVariant = Theme.Monochrome;
        compare(variantSpy.count, 2);
        compare(schemeSpy.count, 2);
        tree.Theme.colorSchemeVariant = undefined;
        compare(variantSpy.count, 3);
        compare(schemeSpy.count, 3);
    }

    // The last schemes are kept by what they were computed from (theme.cpp), the variant and the
    // overrides among it
    function test_keptSchemesDoNotMixVariants() {
        const first = createTree();
        const second = createTree();
        for (const tree of [first, second]) {
            tree.Theme.brightness = Theme.Light;
            tree.Theme.colorSchemeSeed = seed;
        }
        first.Theme.colorSchemeVariant = Theme.Rainbow;
        for (let i = 0; i < 3; ++i) {
            second.Theme.colorSchemeVariant = Theme.Monochrome;
            compareColor(second.Theme.colorScheme.primary, "#000000", "monochrome");
            second.Theme.colorSchemeVariant = Theme.TonalSpot;
            compareColor(second.Theme.colorScheme.primary, seedLightPrimary, "tonal spot");
            second.Theme.colorSchemeVariant = Theme.Rainbow;
            verify(first.Theme.colorScheme === second.Theme.colorScheme);
        }
        first.Theme.colorSchemeOverrides = {
            error: "#123456"
        };
        second.Theme.colorSchemeOverrides = {
            error: "#123456"
        };
        second.Theme.colorSchemeVariant = Theme.Monochrome;
        compareColor(first.Theme.colorScheme.primary, "#315da8", "rainbow with an override");
        compareColor(second.Theme.colorScheme.primary, "#000000", "monochrome with an override");
        compareColor(second.Theme.colorScheme.error, "#123456", "the override");
    }

    function test_overridesStandInTheScheme() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        tree.Theme.colorSchemeOverrides = {
            primary: "#007aff",
            surface: Qt.rgba(1, 1, 1, 1),
            onSurface: undefined
        };
        compareColor(tree.Theme.colorScheme.primary, "#007aff", "a name of a color");
        compareColor(tree.Theme.colorScheme.surface, "#ffffff", "a color");
        compareColor(tree.Theme.colorScheme.onPrimary, "#ffffff", "a role left alone");
        compareColor(tree.Theme.colorScheme.surfaceTint, baselineLightPrimary, "surfaceTint");
        compareColor(tree.boundPrimary, "#007aff", "binding below");
        compare(Object.keys(tree.Theme.colorSchemeOverrides).length, 2);

        // over the scheme of a seed and in the other brightness too
        tree.Theme.colorSchemeSeed = seed;
        compareColor(tree.Theme.colorScheme.primary, "#007aff", "over the seed's");
        tree.Theme.brightness = Theme.Dark;
        compareColor(tree.Theme.colorScheme.primary, "#007aff", "dark");
        compare(tree.Theme.colorScheme.brightness, Theme.Dark);

        tree.Theme.colorSchemeOverrides = undefined;
        compareColor(tree.Theme.colorScheme.primary, seedDarkPrimary, "after the reset");
        compareColor(tree.boundPrimary, seedDarkPrimary, "binding after the reset");
    }

    function test_overridesAreInheritedAsAWhole() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        tree.Theme.colorSchemeOverrides = {
            primary: "#ff0000",
            surface: "#ffffff"
        };
        tree.child.Theme.colorSchemeOverrides = {
            primary: "#00ff00"
        };
        compareColor(tree.boundPrimary, "#00ff00", "the child's");
        const scheme = tree.grandchild.Theme.colorScheme;
        compareColor(scheme.surface, baselineLightSurface, "not the parent's");
        tree.child.Theme.colorSchemeOverrides = {};
        compareColor(tree.boundPrimary, baselineLightPrimary, "none");
        tree.child.Theme.colorSchemeOverrides = undefined;
        compareColor(tree.boundPrimary, "#ff0000", "the parent's again");
    }

    function test_overridesSignalOncePerChange() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        compareColor(tree.boundPrimary, baselineLightPrimary, "start");
        schemeSpy.target = tree.grandchild.Theme;
        schemeSpy.clear();
        overridesSpy.target = tree.grandchild.Theme;
        overridesSpy.clear();
        tree.Theme.colorSchemeOverrides = {
            primary: "#ff0000"
        };
        compare(schemeSpy.count, 1);
        compare(overridesSpy.count, 1);
        // the same color, written otherwise
        tree.Theme.colorSchemeOverrides = {
            primary: Qt.rgba(1, 0, 0, 1)
        };
        compare(schemeSpy.count, 1);
        compare(overridesSpy.count, 1);
    }

    function test_overridesThatAreNone() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        ignoreWarning(/no role of a color scheme is named "background"/);
        ignoreWarning(/not a color for surface/);
        tree.Theme.colorSchemeOverrides = {
            background: "#ff0000",
            surface: "no color",
            primary: "#00ff00"
        };
        compareColor(tree.Theme.colorScheme.primary, "#00ff00", "the valid one");
        compareColor(tree.Theme.colorScheme.surface, baselineLightSurface, "the invalid one");
        compare(Object.keys(tree.Theme.colorSchemeOverrides).length, 1);
    }

    name: "ThemeColors"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: treeComponent

        Tree {}
    }

    // The seed above and the roles below, and the reverse
    function test_seedAndOverridesOnDifferentItems() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        tree.Theme.colorSchemeSeed = "#336699";
        const seeded = tree.grandchild.Theme.colorScheme.secondary;
        tree.child.Theme.colorSchemeOverrides = {
            primary: "#ff0000"
        };
        compareColor(tree.boundPrimary, "#ff0000", "the role below the seed");
        compareColor(tree.grandchild.Theme.colorScheme.secondary, seeded, "the seed's above it");

        const other = createTree();
        other.Theme.brightness = Theme.Light;
        other.Theme.colorSchemeOverrides = {
            primary: "#ff0000"
        };
        other.child.Theme.colorSchemeSeed = "#336699";
        compareColor(other.boundPrimary, "#ff0000", "the role above the seed");
        compareColor(other.grandchild.Theme.colorScheme.secondary, seeded, "the seed's below it");
    }

    SignalSpy {
        id: overridesSpy

        signalName: "colorSchemeOverridesChanged"
    }

    SignalSpy {
        id: variantSpy

        signalName: "colorSchemeVariantChanged"
    }

    SignalSpy {
        id: schemeSpy

        signalName: "colorSchemeChanged"
    }
}
