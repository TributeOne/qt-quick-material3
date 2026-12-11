// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Theme.visualDensity and Theme.tapTargetSize: what the platform an item has or inherits
// gives, and the arithmetic a control does with the density.
TestCase {
    id: testCase

    component Tree: Item {
        property alias child: childItem
        property alias grandchild: grandchildItem
        // bindings, as a control has them: they have to follow every change
        readonly property real boundHeight: grandchildItem.Theme.visualDensity.adjustedHeight(40)
        readonly property int boundTapTargetSize: grandchildItem.Theme.tapTargetSize

        Item {
            id: childItem

            Item {
                id: grandchildItem
            }
        }
    }

    function createTree(): Tree {
        return createTemporaryObject(treeComponent, testCase) as Tree;
    }

    function cleanup() {
        densitySpy.target = null;
        tapTargetSpy.target = null;
    }

    function test_enumerators() {
        // the order of the source's MaterialTapTargetSize, theme_data.dart:186-197
        compare(Theme.Padded, 0);
        compare(Theme.ShrinkWrap, 1);
    }

    function test_densityFollowsPlatform_data() {
        // VisualDensity.defaultDensityForPlatform, theme_data.dart:3374-3379, with
        // standard (:3327) and compact (:3347)
        return [
            {
                "tag": "android",
                "platform": Theme.Android,
                "density": 0
            },
            {
                "tag": "fuchsia",
                "platform": Theme.Fuchsia,
                "density": 0
            },
            {
                "tag": "ios",
                "platform": Theme.IOS,
                "density": 0
            },
            {
                "tag": "linux",
                "platform": Theme.Linux,
                "density": -2
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS,
                "density": -2
            },
            {
                "tag": "windows",
                "platform": Theme.Windows,
                "density": -2
            }
        ];
    }

    function test_densityFollowsPlatform(data) {
        const tree = createTree();
        verify(tree);
        tree.Theme.platform = data.platform;
        compare(tree.Theme.visualDensity.horizontal, data.density);
        compare(tree.Theme.visualDensity.vertical, data.density);
        // theme_data.dart:3429-3436
        compare(tree.Theme.visualDensity.baseSizeAdjustment, Qt.point(data.density * 4, data.density * 4));
        compare(tree.grandchild.Theme.visualDensity.vertical, data.density);
    }

    function test_tapTargetSizeFollowsPlatform_data() {
        // theme_data.dart:479-488
        return [
            {
                "tag": "android",
                "platform": Theme.Android,
                "size": Theme.Padded
            },
            {
                "tag": "fuchsia",
                "platform": Theme.Fuchsia,
                "size": Theme.Padded
            },
            {
                "tag": "ios",
                "platform": Theme.IOS,
                "size": Theme.Padded
            },
            {
                "tag": "linux",
                "platform": Theme.Linux,
                "size": Theme.ShrinkWrap
            },
            {
                "tag": "macos",
                "platform": Theme.MacOS,
                "size": Theme.ShrinkWrap
            },
            {
                "tag": "windows",
                "platform": Theme.Windows,
                "size": Theme.ShrinkWrap
            }
        ];
    }

    function test_tapTargetSizeFollowsPlatform(data) {
        const tree = createTree();
        tree.Theme.platform = data.platform;
        compare(tree.Theme.tapTargetSize, data.size);
        compare(tree.grandchild.Theme.tapTargetSize, data.size);
    }

    // What the first controls do with the density: effectiveConstraints,
    // theme_data.dart:3454-3468
    function test_adjustedSizes() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        const standard = tree.Theme.visualDensity;
        compare(standard.adjustedHeight(40), 40);
        compare(standard.adjustedHeight(48), 48);
        compare(standard.adjustedHeight(56), 56);
        compare(standard.adjustedHeight(72), 72);
        compare(standard.adjustedHeight(88), 88);
        compare(standard.adjustedWidth(64), 64);

        tree.Theme.platform = Theme.Windows;
        const compact = tree.Theme.visualDensity;
        compare(compact.adjustedHeight(40), 32);
        compare(compact.adjustedHeight(48), 40);
        compare(compact.adjustedHeight(56), 48);
        compare(compact.adjustedHeight(72), 64);
        compare(compact.adjustedHeight(88), 80);
        compare(compact.adjustedWidth(64), 56);
        // never below nothing
        compare(compact.adjustedHeight(4), 0);
    }

    function test_childrenFollowLive() {
        const tree = createTree();
        tree.Theme.platform = Theme.IOS;
        compare(tree.boundHeight, 40);
        compare(tree.boundTapTargetSize, Theme.Padded);

        tree.Theme.platform = Theme.MacOS;
        compare(tree.boundHeight, 32);
        compare(tree.boundTapTargetSize, Theme.ShrinkWrap);

        // a platform set further down wins from there on
        tree.child.Theme.platform = Theme.Android;
        compare(tree.Theme.visualDensity.vertical, -2);
        compare(tree.boundHeight, 40);
        compare(tree.boundTapTargetSize, Theme.Padded);

        tree.child.Theme.platform = undefined;
        compare(tree.boundHeight, 32);
        compare(tree.boundTapTargetSize, Theme.ShrinkWrap);
    }

    function test_changeSignalsFireOncePerChange() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        // attach the grandchild's object before anything changes
        compare(tree.grandchild.Theme.tapTargetSize, Theme.Padded);
        densitySpy.target = tree.grandchild.Theme;
        tapTargetSpy.target = tree.grandchild.Theme;
        densitySpy.clear();
        tapTargetSpy.clear();

        tree.Theme.platform = Theme.Linux;
        compare(densitySpy.count, 1);
        compare(tapTargetSpy.count, 1);
        // another desktop platform: the same values
        tree.Theme.platform = Theme.Windows;
        compare(densitySpy.count, 1);
        compare(tapTargetSpy.count, 1);
        tree.Theme.platform = Theme.Fuchsia;
        compare(densitySpy.count, 2);
        compare(tapTargetSpy.count, 2);
        // inputs that do not go into either
        tree.Theme.brightness = Theme.Dark;
        tree.Theme.fontFamily = "Family A";
        compare(densitySpy.count, 2);
        compare(tapTargetSpy.count, 2);
    }

    function test_minInteractiveDimension() {
        const tree = createTree();
        // kMinInteractiveDimension, constants.dart:27
        compare(tree.Theme.minInteractiveDimension, 48);
        compare(tree.grandchild.Theme.minInteractiveDimension, 48);
    }

    name: "ThemeDensity"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: treeComponent

        Tree {}
    }

    SignalSpy {
        id: densitySpy

        signalName: "visualDensityChanged"
    }

    SignalSpy {
        id: tapTargetSpy

        signalName: "tapTargetSizeChanged"
    }
}
