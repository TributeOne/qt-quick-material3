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

    name: "ThemeColors"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: treeComponent

        Tree {}
    }

    SignalSpy {
        id: schemeSpy

        signalName: "colorSchemeChanged"
    }
}
