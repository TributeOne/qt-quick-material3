// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

TestCase {
    id: testCase

    component Tree: Item {
        property alias child: childItem
        property alias grandchild: grandchildItem

        Item {
            id: childItem

            Item {
                id: grandchildItem
            }
        }
    }

    component PopupWindow: ApplicationWindow {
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

    function createTree(): Tree {
        return createTemporaryObject(treeComponent, testCase) as Tree;
    }

    // The platform this test runs on, as Theme names it
    function hostPlatform(): int {
        switch (Qt.platform.os) {
        case "android":
            return Theme.Android;
        case "ios":
            return Theme.IOS;
        case "osx":
            return Theme.MacOS;
        case "windows":
            return Theme.Windows;
        default:
            return Theme.Linux;
        }
    }

    function cleanup() {
        Application.styleHints.colorScheme = Qt.ColorScheme.Unknown;
    }

    function test_defaults() {
        const tree = createTree();
        verify(tree);
        compare(tree.Theme.brightness, Theme.System);
        compare(tree.Theme.platform, hostPlatform());
        compare(tree.Theme.fontFamily, "");
        verify(!tree.Theme.colorSchemeSeed.valid);
        compare(tree.Theme.dark, Application.styleHints.colorScheme === Qt.ColorScheme.Dark);
    }

    function test_enumerators() {
        // the order of the source's TargetPlatform
        compare(Theme.Android, 0);
        compare(Theme.Fuchsia, 1);
        compare(Theme.IOS, 2);
        compare(Theme.Linux, 3);
        compare(Theme.MacOS, 4);
        compare(Theme.Windows, 5);
        compare(Theme.System, 0);
        compare(Theme.Light, 1);
        compare(Theme.Dark, 2);
        compare(Theme.PlatformControls, 0);
        compare(Theme.StyleControls, 1);
    }

    function test_childInheritsFromParent() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Dark;
        tree.Theme.platform = Theme.Fuchsia;
        tree.Theme.fontFamily = "Family A";
        tree.Theme.colorSchemeSeed = "#336699";

        compare(tree.child.Theme.brightness, Theme.Dark);
        compare(tree.child.Theme.platform, Theme.Fuchsia);
        compare(tree.child.Theme.fontFamily, "Family A");
        verify(Qt.colorEqual(tree.child.Theme.colorSchemeSeed, "#336699"));
        compare(tree.child.Theme.dark, true);

        compare(tree.grandchild.Theme.brightness, Theme.Dark);
        compare(tree.grandchild.Theme.platform, Theme.Fuchsia);
        compare(tree.grandchild.Theme.fontFamily, "Family A");
        verify(Qt.colorEqual(tree.grandchild.Theme.colorSchemeSeed, "#336699"));
        compare(tree.grandchild.Theme.dark, true);
    }

    function test_childFollowsLaterChanges() {
        const tree = createTree();
        // attach the child's object before the parent's values change
        compare(tree.grandchild.Theme.brightness, Theme.System);

        tree.Theme.brightness = Theme.Light;
        compare(tree.grandchild.Theme.brightness, Theme.Light);
        compare(tree.grandchild.Theme.dark, false);
        tree.Theme.brightness = Theme.Dark;
        compare(tree.grandchild.Theme.brightness, Theme.Dark);
        compare(tree.grandchild.Theme.dark, true);
    }

    function test_explicitValueWins() {
        const tree = createTree();
        tree.child.Theme.brightness = Theme.Light;
        tree.child.Theme.platform = Theme.Windows;
        tree.child.Theme.fontFamily = "Family B";
        tree.child.Theme.colorSchemeSeed = "#112233";

        tree.Theme.brightness = Theme.Dark;
        tree.Theme.platform = Theme.Android;
        tree.Theme.fontFamily = "Family A";
        tree.Theme.colorSchemeSeed = "#336699";

        compare(tree.child.Theme.brightness, Theme.Light);
        compare(tree.child.Theme.platform, Theme.Windows);
        compare(tree.child.Theme.fontFamily, "Family B");
        verify(Qt.colorEqual(tree.child.Theme.colorSchemeSeed, "#112233"));
        compare(tree.child.Theme.dark, false);
        // and what lies below takes the nearest explicit value
        compare(tree.grandchild.Theme.brightness, Theme.Light);
        compare(tree.grandchild.Theme.platform, Theme.Windows);
        compare(tree.grandchild.Theme.fontFamily, "Family B");
        verify(Qt.colorEqual(tree.grandchild.Theme.colorSchemeSeed, "#112233"));
    }

    function test_explicitValueEqualToInheritedStays() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        // the same value as the inherited one, but set: it no longer follows the parent
        tree.child.Theme.brightness = Theme.Light;
        tree.Theme.brightness = Theme.Dark;
        compare(tree.child.Theme.brightness, Theme.Light);
    }

    function test_resetReturnsToInherited() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Dark;
        tree.Theme.platform = Theme.Android;
        tree.Theme.fontFamily = "Family A";
        tree.Theme.colorSchemeSeed = "#336699";
        tree.child.Theme.brightness = Theme.Light;
        tree.child.Theme.platform = Theme.Windows;
        tree.child.Theme.fontFamily = "Family B";
        tree.child.Theme.colorSchemeSeed = "#112233";

        tree.child.Theme.brightness = undefined;
        tree.child.Theme.platform = undefined;
        tree.child.Theme.fontFamily = undefined;
        tree.child.Theme.colorSchemeSeed = undefined;

        compare(tree.child.Theme.brightness, Theme.Dark);
        compare(tree.child.Theme.platform, Theme.Android);
        compare(tree.child.Theme.fontFamily, "Family A");
        verify(Qt.colorEqual(tree.child.Theme.colorSchemeSeed, "#336699"));
        compare(tree.child.Theme.dark, true);
        compare(tree.grandchild.Theme.brightness, Theme.Dark);

        // and it follows the parent again
        tree.Theme.brightness = Theme.Light;
        compare(tree.child.Theme.brightness, Theme.Light);
    }

    function test_resetWithoutParentReturnsToDefaults() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Dark;
        tree.Theme.platform = Theme.Fuchsia;
        tree.Theme.fontFamily = "Family A";
        tree.Theme.colorSchemeSeed = "#336699";

        tree.Theme.brightness = undefined;
        tree.Theme.platform = undefined;
        tree.Theme.fontFamily = undefined;
        tree.Theme.colorSchemeSeed = undefined;

        compare(tree.Theme.brightness, Theme.System);
        compare(tree.Theme.platform, hostPlatform());
        compare(tree.Theme.fontFamily, "");
        verify(!tree.Theme.colorSchemeSeed.valid);
    }

    // A popup takes its values from its parent item, the item that declares it, also once
    // it is open and Qt has hung it into the window's overlay (decision 0017). More cases
    // in tst_popuptheme.qml.
    function test_popupInheritsFromItsParentItem() {
        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.brightness = Theme.Dark;
        window.Theme.platform = Theme.Fuchsia;
        window.Theme.fontFamily = "Family A";
        window.Theme.colorSchemeSeed = "#336699";
        // what the popup follows, and its content with it
        window.pane.Theme.platform = Theme.Windows;

        window.popup.open();
        compare(window.popup.Theme.brightness, Theme.Dark);
        compare(window.popup.Theme.platform, Theme.Windows);
        compare(window.popup.Theme.fontFamily, "Family A");
        verify(Qt.colorEqual(window.popup.Theme.colorSchemeSeed, "#336699"));
        compare(window.popup.Theme.dark, true);
        compare(window.popupContent.Theme.brightness, Theme.Dark);
        compare(window.popupContent.Theme.platform, Theme.Windows);
        compare(window.popupContent.Theme.dark, true);

        window.Theme.brightness = Theme.Light;
        compare(window.popup.Theme.brightness, Theme.Light);
        compare(window.popupContent.Theme.dark, false);

        // a value set on the popup wins there and below
        window.popup.Theme.brightness = Theme.Dark;
        compare(window.popupContent.Theme.dark, true);
        window.popup.close();
    }

    function test_selectionControlsDefaultToThePlatforms() {
        const tree = createTree();
        compare(tree.grandchild.Theme.selectionControls, Theme.PlatformControls);
    }

    function test_selectionControlsInherited() {
        const tree = createTree();
        // attach the grandchild's object before the parent's value changes
        compare(tree.grandchild.Theme.selectionControls, Theme.PlatformControls);
        tree.Theme.selectionControls = Theme.StyleControls;
        compare(tree.grandchild.Theme.selectionControls, Theme.StyleControls);

        // and by a popup from its parent item
        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.selectionControls = Theme.StyleControls;
        compare(window.popupContent.Theme.selectionControls, Theme.StyleControls);
        window.pane.Theme.selectionControls = Theme.PlatformControls;
        compare(window.popupContent.Theme.selectionControls, Theme.PlatformControls);
    }

    function test_selectionControlsResetFollowsTheParent() {
        const tree = createTree();
        tree.Theme.selectionControls = Theme.StyleControls;
        tree.child.Theme.selectionControls = Theme.PlatformControls;
        compare(tree.grandchild.Theme.selectionControls, Theme.PlatformControls);

        tree.child.Theme.selectionControls = undefined;
        compare(tree.grandchild.Theme.selectionControls, Theme.StyleControls);
        tree.Theme.selectionControls = Theme.PlatformControls;
        compare(tree.grandchild.Theme.selectionControls, Theme.PlatformControls);
    }

    // Whose look the style's parts of a selection have: the platform's family unless set,
    // inherited as selectionControls is, also by a popup from its parent item, and reset to the
    // parent's
    function test_selectionLookInherited() {
        const tree = createTree();
        compare(tree.grandchild.Theme.selectionLook, Theme.PlatformLook);
        tree.Theme.selectionLook = Theme.MaterialLook;
        compare(tree.grandchild.Theme.selectionLook, Theme.MaterialLook);
        tree.child.Theme.selectionLook = Theme.PlatformLook;
        compare(tree.grandchild.Theme.selectionLook, Theme.PlatformLook);
        tree.child.Theme.selectionLook = undefined;
        compare(tree.grandchild.Theme.selectionLook, Theme.MaterialLook);

        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.selectionLook = Theme.MaterialLook;
        compare(window.popupContent.Theme.selectionLook, Theme.MaterialLook);
        window.pane.Theme.selectionLook = Theme.PlatformLook;
        compare(window.popupContent.Theme.selectionLook, Theme.PlatformLook);
        compare(Theme.PlatformLook, 0);
        compare(Theme.MaterialLook, 1);
    }

    // Whether the toolbar of a selection offers Share: off unless set, inherited as
    // selectionControls is, also by a popup from its parent item, and reset to the parent's
    function test_selectionShareInherited() {
        const tree = createTree();
        compare(tree.grandchild.Theme.selectionShare, false);
        tree.Theme.selectionShare = true;
        compare(tree.grandchild.Theme.selectionShare, true);
        tree.child.Theme.selectionShare = false;
        compare(tree.grandchild.Theme.selectionShare, false);
        tree.child.Theme.selectionShare = undefined;
        compare(tree.grandchild.Theme.selectionShare, true);

        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.selectionShare = true;
        compare(window.popupContent.Theme.selectionShare, true);
        window.pane.Theme.selectionShare = false;
        compare(window.popupContent.Theme.selectionShare, false);
    }

    // The tools that take over the menu and the magnifier of a selection on iOS (decision
    // 0024): none unless set, inherited as selectionShare is, and reset to the parent's
    function test_selectionToolsInherited() {
        const tree = createTree();
        compare(tree.grandchild.Theme.selectionMenu, null);
        compare(tree.grandchild.Theme.selectionLoupe, null);
        const menu = createTemporaryObject(toolComponent, testCase);
        const loupe = createTemporaryObject(toolComponent, testCase);
        tree.Theme.selectionMenu = menu;
        tree.Theme.selectionLoupe = loupe;
        compare(tree.grandchild.Theme.selectionMenu, menu);
        compare(tree.grandchild.Theme.selectionLoupe, loupe);
        tree.child.Theme.selectionMenu = null;
        compare(tree.grandchild.Theme.selectionMenu, null);
        compare(tree.grandchild.Theme.selectionLoupe, loupe);
        tree.child.Theme.selectionMenu = undefined;
        compare(tree.grandchild.Theme.selectionMenu, menu);

        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.selectionLoupe = loupe;
        compare(window.popupContent.Theme.selectionLoupe, loupe);
    }

    Component {
        id: toolComponent

        QtObject {}
    }

    function test_darkFollowsBrightness() {
        const tree = createTree();
        tree.Theme.brightness = Theme.Light;
        compare(tree.Theme.dark, false);
        darkSpy.target = tree.Theme;
        darkSpy.clear();

        tree.Theme.brightness = Theme.Dark;
        compare(tree.Theme.dark, true);
        compare(darkSpy.count, 1);
        tree.Theme.brightness = Theme.Light;
        compare(tree.Theme.dark, false);
        compare(darkSpy.count, 2);
        darkSpy.target = null;
    }

    function test_systemBrightnessFollowsTheSystemLive() {
        const tree = createTree();
        compare(tree.child.Theme.brightness, Theme.System);

        Application.styleHints.colorScheme = Qt.ColorScheme.Dark;
        if (Application.styleHints.colorScheme !== Qt.ColorScheme.Dark)
            skip("This platform does not let a program set its color scheme");
        compare(tree.Theme.dark, true);
        compare(tree.child.Theme.dark, true);

        Application.styleHints.colorScheme = Qt.ColorScheme.Light;
        compare(tree.Theme.dark, false);
        compare(tree.child.Theme.dark, false);

        // an explicit brightness does not follow the system
        tree.child.Theme.brightness = Theme.Light;
        Application.styleHints.colorScheme = Qt.ColorScheme.Dark;
        compare(tree.Theme.dark, true);
        compare(tree.child.Theme.dark, false);
    }

    name: "Theme"
    when: windowShown
    width: 200
    height: 200
    visible: true

    Component {
        id: treeComponent

        Tree {}
    }

    Component {
        id: windowComponent

        PopupWindow {}
    }

    SignalSpy {
        id: darkSpy

        signalName: "darkChanged"
    }
}
