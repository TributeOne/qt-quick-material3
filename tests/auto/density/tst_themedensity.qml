// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// Theme.visualDensity and Theme.tapTargetSize: what the platform an item has or inherits
// gives, and the arithmetic a control does with the density.
TestCase {
    id: testCase

    component PopupWindow: Window {
        property alias pane: paneItem
        property alias popup: popupControl
        property alias popupContent: popupContentItem

        width: 200
        height: 200
        visible: true

        Item {
            id: paneItem

            anchors.fill: parent

            Popup {
                id: popupControl

                Item {
                    id: popupContentItem
                }
            }
        }
    }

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

    // Densities declared as bindings, as an app writes them (visualdensity.h)
    component Declared: Item {
        id: declaredRoot

        property alias named: namedItem
        property alias namedChild: namedChildItem
        property alias numbers: numbersItem
        property alias switched: switchedItem
        property bool dense: false

        Theme.platform: Theme.Android

        Item {
            id: namedItem

            Theme.visualDensity: "compact"

            Item {
                id: namedChildItem
            }
        }

        Item {
            id: numbersItem

            Theme.visualDensity: ({
                    horizontal: -1,
                    vertical: -1
                })
        }

        Item {
            id: switchedItem

            Theme.visualDensity: declaredRoot.dense ? "compact" : ({
                    horizontal: 1,
                    vertical: 0
                })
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
        // the order of the source's MaterialTapTargetSize, theme_data.dart:187-198
        compare(Theme.Padded, 0);
        compare(Theme.ShrinkWrap, 1);
    }

    function test_densityFollowsPlatform_data() {
        // VisualDensity.defaultDensityForPlatform, theme_data.dart:3409-3414, with
        // standard (:3362) and compact (:3382)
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
        // theme_data.dart:3464-3471
        compare(tree.Theme.visualDensity.baseSizeAdjustment, Qt.point(data.density * 4, data.density * 4));
        compare(tree.grandchild.Theme.visualDensity.vertical, data.density);
    }

    function test_tapTargetSizeFollowsPlatform_data() {
        // theme_data.dart:481-490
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
    // theme_data.dart:3489-3503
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

    // Set, the density and the tap target size hold for the item and below whatever the
    // platform; reset, they are the platform's again (ThemeData's ??=, theme_data.dart:481-493)
    function test_setAndReset() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        compare(tree.boundHeight, 40);
        compare(tree.boundTapTargetSize, Theme.Padded);

        tree.Theme.visualDensity = "compact";
        tree.Theme.tapTargetSize = Theme.ShrinkWrap;
        compare(tree.Theme.visualDensity.vertical, -2);
        compare(tree.boundHeight, 32);
        compare(tree.boundTapTargetSize, Theme.ShrinkWrap);

        // the platform no longer decides
        tree.Theme.platform = Theme.IOS;
        compare(tree.boundHeight, 32);
        compare(tree.boundTapTargetSize, Theme.ShrinkWrap);
        tree.Theme.platform = Theme.MacOS;

        tree.Theme.visualDensity = undefined;
        tree.Theme.tapTargetSize = undefined;
        // the platform's, MacOS
        compare(tree.Theme.visualDensity.horizontal, -2);
        compare(tree.Theme.tapTargetSize, Theme.ShrinkWrap);
        tree.Theme.platform = Theme.Android;
        compare(tree.boundHeight, 40);
        compare(tree.boundTapTargetSize, Theme.Padded);
    }

    // A value set further down wins there; a reset follows the parent's value, set or not
    function test_inherited() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        tree.Theme.visualDensity = "comfortable";
        tree.Theme.tapTargetSize = Theme.ShrinkWrap;
        compare(tree.grandchild.Theme.visualDensity.vertical, -1);
        compare(tree.boundHeight, 36);
        compare(tree.boundTapTargetSize, Theme.ShrinkWrap);

        // a platform set below does not undo what the parent set
        tree.child.Theme.platform = Theme.IOS;
        compare(tree.boundHeight, 36);

        tree.child.Theme.visualDensity = "standard";
        tree.child.Theme.tapTargetSize = Theme.Padded;
        compare(tree.boundHeight, 40);
        compare(tree.boundTapTargetSize, Theme.Padded);
        compare(tree.Theme.visualDensity.vertical, -1);

        tree.child.Theme.visualDensity = undefined;
        tree.child.Theme.tapTargetSize = undefined;
        compare(tree.boundHeight, 36);
        compare(tree.boundTapTargetSize, Theme.ShrinkWrap);

        // without anything set the child's own platform decides again
        tree.Theme.visualDensity = undefined;
        tree.Theme.tapTargetSize = undefined;
        tree.Theme.platform = Theme.Windows;
        compare(tree.Theme.visualDensity.vertical, -2);
        compare(tree.boundHeight, 40);
        compare(tree.boundTapTargetSize, Theme.Padded);
    }

    // A popup takes them from its parent item, also a change while it is open
    function test_popup() {
        const window = createTemporaryObject(popupWindowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.platform = Theme.Android;
        window.Theme.visualDensity = "compact";
        window.popup.open();
        compare(window.popupContent.Theme.visualDensity.vertical, -2);
        compare(window.popupContent.Theme.tapTargetSize, Theme.Padded);
        window.pane.Theme.tapTargetSize = Theme.ShrinkWrap;
        window.pane.Theme.visualDensity = ({
                horizontal: 1,
                vertical: -3
            });
        compare(window.popupContent.Theme.tapTargetSize, Theme.ShrinkWrap);
        compare(window.popupContent.Theme.visualDensity.horizontal, 1);
        compare(window.popupContent.Theme.visualDensity.vertical, -3);
        window.popup.close();
    }

    // From QML: a name of the source's densities, or the two numbers
    function test_construction() {
        const tree = createTree();
        tree.Theme.visualDensity = ({
                horizontal: -1,
                vertical: 2
            });
        compare(tree.Theme.visualDensity.horizontal, -1);
        compare(tree.Theme.visualDensity.vertical, 2);
        compare(tree.Theme.visualDensity.adjustedWidth(64), 60);
        compare(tree.Theme.visualDensity.adjustedHeight(40), 48);
        // a number left out is 0
        tree.Theme.visualDensity = ({
                vertical: -4
            });
        compare(tree.Theme.visualDensity.horizontal, 0);
        compare(tree.Theme.visualDensity.vertical, -4);
        // theme_data.dart:3362, :3372, :3382
        tree.Theme.visualDensity = "comfortable";
        compare(tree.Theme.visualDensity.horizontal, -1);
        tree.Theme.visualDensity = "standard";
        compare(tree.Theme.visualDensity.horizontal, 0);

        ignoreWarning(/"tight"/);
        tree.Theme.visualDensity = "tight";
        compare(tree.Theme.visualDensity.horizontal, 0);
        compare(tree.Theme.visualDensity.vertical, 0);

        // kept between -4 and 4 (theme_data.dart:3346-3355)
        ignoreWarning(/horizontal/);
        ignoreWarning(/vertical/);
        tree.Theme.visualDensity = ({
                horizontal: -7,
                vertical: 9
            });
        compare(tree.Theme.visualDensity.horizontal, -4);
        compare(tree.Theme.visualDensity.vertical, 4);
    }

    // One signal per change of the value in effect, set or from the platform
    function test_setChangeSignalsFireOncePerChange() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        compare(tree.grandchild.Theme.tapTargetSize, Theme.Padded);
        densitySpy.target = tree.grandchild.Theme;
        tapTargetSpy.target = tree.grandchild.Theme;
        densitySpy.clear();
        tapTargetSpy.clear();

        tree.Theme.visualDensity = "compact";
        tree.Theme.tapTargetSize = Theme.ShrinkWrap;
        compare(densitySpy.count, 1);
        compare(tapTargetSpy.count, 1);
        tree.Theme.visualDensity = "compact";
        tree.Theme.tapTargetSize = Theme.ShrinkWrap;
        compare(densitySpy.count, 1);
        compare(tapTargetSpy.count, 1);
        // the platform's values are the same as the set ones
        tree.Theme.platform = Theme.Linux;
        tree.Theme.visualDensity = undefined;
        tree.Theme.tapTargetSize = undefined;
        compare(densitySpy.count, 1);
        compare(tapTargetSpy.count, 1);
        tree.Theme.platform = Theme.IOS;
        compare(densitySpy.count, 2);
        compare(tapTargetSpy.count, 2);
        // a value set equal to the platform's
        tree.Theme.tapTargetSize = Theme.Padded;
        compare(tapTargetSpy.count, 2);
        tree.Theme.platform = Theme.Windows;
        compare(densitySpy.count, 3);
        compare(tapTargetSpy.count, 2);
    }

    // The two forms of visualdensity.h as bindings declared on an item, not assigned in a
    // function; a binding that changes sets the new value
    function test_declaredBindings() {
        const declared = createTemporaryObject(declaredComponent, testCase) as Declared;
        verify(declared);
        compare(declared.named.Theme.visualDensity.horizontal, -2);
        compare(declared.named.Theme.visualDensity.vertical, -2);
        compare(declared.namedChild.Theme.visualDensity.vertical, -2);
        compare(declared.namedChild.Theme.visualDensity.adjustedHeight(40), 32);
        compare(declared.numbers.Theme.visualDensity.horizontal, -1);
        compare(declared.numbers.Theme.visualDensity.vertical, -1);
        compare(declared.numbers.Theme.visualDensity.adjustedWidth(64), 60);
        compare(declared.switched.Theme.visualDensity.horizontal, 1);
        compare(declared.switched.Theme.visualDensity.vertical, 0);
        // Android's own is standard: these are the declared ones
        compare(declared.Theme.visualDensity.vertical, 0);

        declared.dense = true;
        compare(declared.switched.Theme.visualDensity.horizontal, -2);
        compare(declared.switched.Theme.visualDensity.vertical, -2);
        // the platform does not undo them
        declared.Theme.platform = Theme.MacOS;
        compare(declared.numbers.Theme.visualDensity.vertical, -1);
        compare(declared.named.Theme.visualDensity.vertical, -2);
        declared.dense = false;
        compare(declared.switched.Theme.visualDensity.horizontal, 1);
    }

    // A name the source does not have is refused with a warning, and the density stays, as a
    // refused text scale does (decision 0027)
    function test_unknownNameKeepsTheDensity() {
        const tree = createTree();
        tree.Theme.platform = Theme.Android;
        tree.Theme.visualDensity = "compact";
        densitySpy.target = tree.grandchild.Theme;
        densitySpy.clear();
        ignoreWarning(/"tight"/);
        ignoreWarning(/visualDensity/);
        tree.Theme.visualDensity = "tight";
        compare(tree.Theme.visualDensity.vertical, -2);
        compare(tree.grandchild.Theme.visualDensity.horizontal, -2);
        compare(densitySpy.count, 0);
        // not set: it stays not set, and follows the platform
        tree.Theme.visualDensity = undefined;
        ignoreWarning(/"dense"/);
        ignoreWarning(/visualDensity/);
        tree.Theme.visualDensity = "dense";
        tree.Theme.platform = Theme.MacOS;
        compare(tree.Theme.visualDensity.vertical, -2);
        tree.Theme.platform = Theme.Android;
        compare(tree.Theme.visualDensity.vertical, 0);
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

    Component {
        id: declaredComponent

        Declared {}
    }

    Component {
        id: popupWindowComponent

        PopupWindow {}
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
