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

    // A popup that sets its own text scale
    component OwnScaleWindow: ApplicationWindow {
        property alias pane: ownScalePane
        property alias popup: ownScalePopup
        property alias popupContent: ownScaleContent

        width: 200
        height: 200
        visible: true

        Item {
            id: ownScalePane

            anchors.fill: parent

            Popup {
                id: ownScalePopup

                Theme.textScale: 0.9

                Item {
                    id: ownScaleContent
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
        compare(tree.Theme.textScale, 1);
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

    // Which level of Material 3 the components have: Material 3 unless set, inherited as
    // selectionLook is, also by a popup from its parent item, and reset to the parent's
    function test_styleVariantInherited() {
        const tree = createTree();
        compare(tree.grandchild.Theme.styleVariant, Theme.Material3);
        tree.Theme.styleVariant = Theme.Material3Expressive;
        compare(tree.grandchild.Theme.styleVariant, Theme.Material3Expressive);
        tree.child.Theme.styleVariant = Theme.Material3;
        compare(tree.grandchild.Theme.styleVariant, Theme.Material3);
        compare(tree.Theme.styleVariant, Theme.Material3Expressive);
        tree.child.Theme.styleVariant = undefined;
        compare(tree.grandchild.Theme.styleVariant, Theme.Material3Expressive);
        tree.Theme.styleVariant = undefined;
        compare(tree.grandchild.Theme.styleVariant, Theme.Material3);

        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        compare(window.popupContent.Theme.styleVariant, Theme.Material3);
        window.Theme.styleVariant = Theme.Material3Expressive;
        compare(window.popupContent.Theme.styleVariant, Theme.Material3Expressive);
        window.pane.Theme.styleVariant = Theme.Material3;
        compare(window.popupContent.Theme.styleVariant, Theme.Material3);
        window.popup.Theme.styleVariant = Theme.Material3Expressive;
        compare(window.popupContent.Theme.styleVariant, Theme.Material3Expressive);
        // the enumerators of StyleVariant, in its order (theme_data.dart:201-215)
        compare(Theme.Material3, 0);
        compare(Theme.Material3Expressive, 1);
    }

    // Which icons are drawn: the source's unless set, inherited and reset in the same way, in a
    // popup too
    function test_iconSetInherited() {
        const tree = createTree();
        compare(tree.grandchild.Theme.iconSet, Theme.MaterialIcons);
        tree.Theme.iconSet = Theme.MaterialSymbolsRounded;
        compare(tree.grandchild.Theme.iconSet, Theme.MaterialSymbolsRounded);
        tree.child.Theme.iconSet = Theme.MaterialIcons;
        compare(tree.grandchild.Theme.iconSet, Theme.MaterialIcons);
        tree.child.Theme.iconSet = undefined;
        compare(tree.grandchild.Theme.iconSet, Theme.MaterialSymbolsRounded);
        tree.Theme.iconSet = undefined;
        compare(tree.grandchild.Theme.iconSet, Theme.MaterialIcons);

        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.iconSet = Theme.MaterialSymbolsRounded;
        compare(window.popupContent.Theme.iconSet, Theme.MaterialSymbolsRounded);
    }

    // Which of the two sets of springs moves the components of Material 3 Expressive: the
    // expressive one unless set, inherited and reset in the same way
    function test_motionSchemeInherited() {
        const tree = createTree();
        compare(tree.grandchild.Theme.motionScheme, Theme.ExpressiveMotion);
        tree.Theme.motionScheme = Theme.StandardMotion;
        compare(tree.grandchild.Theme.motionScheme, Theme.StandardMotion);
        tree.child.Theme.motionScheme = Theme.ExpressiveMotion;
        compare(tree.grandchild.Theme.motionScheme, Theme.ExpressiveMotion);
        compare(tree.Theme.motionScheme, Theme.StandardMotion);
        tree.child.Theme.motionScheme = undefined;
        compare(tree.grandchild.Theme.motionScheme, Theme.StandardMotion);
        // it does not depend on the style variant
        compare(tree.grandchild.Theme.styleVariant, Theme.Material3);

        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        compare(window.popupContent.Theme.motionScheme, Theme.ExpressiveMotion);
        window.Theme.motionScheme = Theme.StandardMotion;
        compare(window.popupContent.Theme.motionScheme, Theme.StandardMotion);
        window.pane.Theme.motionScheme = Theme.ExpressiveMotion;
        compare(window.popupContent.Theme.motionScheme, Theme.ExpressiveMotion);
        compare(Theme.StandardMotion, 0);
        compare(Theme.ExpressiveMotion, 1);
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

    // The text scale: 1 unless set, inherited as the other inputs are, a value equal to the
    // inherited one stays, reset to the parent's or, without a parent, to 1
    function test_textScaleInherited() {
        const tree = createTree();
        compare(tree.grandchild.Theme.textScale, 1);
        textScaleSpy.target = tree.grandchild.Theme;
        textScaleSpy.clear();

        tree.Theme.textScale = 1.3;
        compare(tree.child.Theme.textScale, 1.3);
        compare(tree.grandchild.Theme.textScale, 1.3);
        compare(textScaleSpy.count, 1);
        tree.Theme.textScale = 1.3;
        compare(textScaleSpy.count, 1);

        tree.child.Theme.textScale = 0.82;
        compare(tree.Theme.textScale, 1.3);
        compare(tree.grandchild.Theme.textScale, 0.82);
        compare(textScaleSpy.count, 2);
        tree.Theme.textScale = 2;
        compare(tree.grandchild.Theme.textScale, 0.82);
        compare(textScaleSpy.count, 2);

        tree.child.Theme.textScale = undefined;
        compare(tree.grandchild.Theme.textScale, 2);
        compare(textScaleSpy.count, 3);
        tree.Theme.textScale = undefined;
        compare(tree.Theme.textScale, 1);
        compare(tree.grandchild.Theme.textScale, 1);
        compare(textScaleSpy.count, 4);
        textScaleSpy.target = null;
    }

    // Native tracking: false unless set, inherited as the other inputs are, reset to the
    // parent's or, without a parent, to false
    function test_nativeTrackingInherited() {
        const tree = createTree();
        compare(tree.Theme.nativeTracking, false);
        compare(tree.grandchild.Theme.nativeTracking, false);
        nativeTrackingSpy.target = tree.grandchild.Theme;
        nativeTrackingSpy.clear();

        tree.Theme.nativeTracking = true;
        compare(tree.child.Theme.nativeTracking, true);
        compare(tree.grandchild.Theme.nativeTracking, true);
        compare(nativeTrackingSpy.count, 1);
        tree.Theme.nativeTracking = true;
        compare(nativeTrackingSpy.count, 1);

        tree.child.Theme.nativeTracking = false;
        compare(tree.Theme.nativeTracking, true);
        compare(tree.grandchild.Theme.nativeTracking, false);
        compare(nativeTrackingSpy.count, 2);

        tree.child.Theme.nativeTracking = undefined;
        compare(tree.grandchild.Theme.nativeTracking, true);
        compare(nativeTrackingSpy.count, 3);
        tree.Theme.nativeTracking = undefined;
        compare(tree.Theme.nativeTracking, false);
        compare(tree.grandchild.Theme.nativeTracking, false);
        compare(nativeTrackingSpy.count, 4);
        nativeTrackingSpy.target = null;
    }

    // A popup takes native tracking from its parent item, also a change while it is open, and
    // its text theme follows where the family is Apple's system font
    function test_nativeTrackingOfAPopup() {
        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.fontFamily = ".AppleSystemUIFont";
        window.Theme.nativeTracking = true;
        window.popup.open();
        compare(window.popup.Theme.nativeTracking, true);
        compare(window.popupContent.Theme.nativeTracking, true);
        const apple = Qt.platform.os === "osx" || Qt.platform.os === "ios";
        compare(window.popupContent.Theme.textTheme.bodyLarge.nativeTracking, window.Theme.textTheme.bodyLarge.nativeTracking);
        compare(window.popupContent.Theme.textTheme.bodyLarge.letterSpacing, 0.5);

        window.pane.Theme.nativeTracking = false;
        compare(window.popup.Theme.nativeTracking, false);
        compare(window.popupContent.Theme.nativeTracking, false);
        compare(window.popupContent.Theme.textTheme.bodyLarge.nativeTracking, false);
        window.pane.Theme.nativeTracking = undefined;
        compare(window.popupContent.Theme.nativeTracking, true);
        if (apple)
            verify(window.popupContent.Theme.textTheme.bodyLarge.nativeTracking);
        window.popup.close();
    }

    // The tooltips: on unless set, inherited as the other inputs are, reset to the parent's
    // or, without a parent, to true
    function test_tooltipsInherited() {
        const tree = createTree();
        compare(tree.Theme.tooltips, true);
        compare(tree.grandchild.Theme.tooltips, true);
        tooltipsSpy.target = tree.grandchild.Theme;
        tooltipsSpy.clear();

        tree.Theme.tooltips = false;
        compare(tree.child.Theme.tooltips, false);
        compare(tree.grandchild.Theme.tooltips, false);
        compare(tooltipsSpy.count, 1);
        tree.Theme.tooltips = false;
        compare(tooltipsSpy.count, 1);

        tree.child.Theme.tooltips = true;
        compare(tree.Theme.tooltips, false);
        compare(tree.grandchild.Theme.tooltips, true);
        compare(tooltipsSpy.count, 2);

        tree.child.Theme.tooltips = undefined;
        compare(tree.grandchild.Theme.tooltips, false);
        compare(tooltipsSpy.count, 3);
        tree.Theme.tooltips = undefined;
        compare(tree.Theme.tooltips, true);
        compare(tree.grandchild.Theme.tooltips, true);
        compare(tooltipsSpy.count, 4);
        tooltipsSpy.target = null;
    }

    // A popup takes the tooltips from its parent item, also a change while it is open
    function test_tooltipsOfAPopup() {
        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.tooltips = false;
        window.popup.open();
        compare(window.popup.Theme.tooltips, false);
        compare(window.popupContent.Theme.tooltips, false);
        window.pane.Theme.tooltips = true;
        compare(window.popup.Theme.tooltips, true);
        compare(window.popupContent.Theme.tooltips, true);
        window.pane.Theme.tooltips = undefined;
        compare(window.popupContent.Theme.tooltips, false);
        window.popup.close();
    }

    // Native line height: false unless set, inherited as the other inputs are, reset to the
    // parent's or, without a parent, to false
    function test_nativeLineHeightInherited() {
        const tree = createTree();
        compare(tree.Theme.nativeLineHeight, false);
        compare(tree.grandchild.Theme.nativeLineHeight, false);
        nativeLineHeightSpy.target = tree.grandchild.Theme;
        nativeLineHeightSpy.clear();

        tree.Theme.nativeLineHeight = true;
        compare(tree.child.Theme.nativeLineHeight, true);
        compare(tree.grandchild.Theme.nativeLineHeight, true);
        compare(tree.grandchild.Theme.nativeTracking, false);
        compare(nativeLineHeightSpy.count, 1);
        tree.Theme.nativeLineHeight = true;
        compare(nativeLineHeightSpy.count, 1);

        tree.child.Theme.nativeLineHeight = false;
        compare(tree.Theme.nativeLineHeight, true);
        compare(tree.grandchild.Theme.nativeLineHeight, false);
        compare(nativeLineHeightSpy.count, 2);

        tree.child.Theme.nativeLineHeight = undefined;
        compare(tree.grandchild.Theme.nativeLineHeight, true);
        compare(nativeLineHeightSpy.count, 3);
        tree.Theme.nativeLineHeight = undefined;
        compare(tree.Theme.nativeLineHeight, false);
        compare(tree.grandchild.Theme.nativeLineHeight, false);
        compare(nativeLineHeightSpy.count, 4);
        nativeLineHeightSpy.target = null;
    }

    // A popup takes native line height from its parent item, also a change while it is open,
    // and its text theme follows where the family is Apple's system font
    function test_nativeLineHeightOfAPopup() {
        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.fontFamily = ".AppleSystemUIFont";
        window.Theme.nativeLineHeight = true;
        window.popup.open();
        compare(window.popup.Theme.nativeLineHeight, true);
        compare(window.popupContent.Theme.nativeLineHeight, true);
        const apple = Qt.platform.os === "osx" || Qt.platform.os === "ios";
        compare(window.popupContent.Theme.textTheme.bodyLarge.nativeLineHeight, apple);
        compare(window.popupContent.Theme.textTheme.bodyLarge.pixelLineHeight, window.Theme.textTheme.bodyLarge.pixelLineHeight);
        compare(window.popupContent.Theme.textTheme.bodyLarge.lineHeight, 1.5);

        window.pane.Theme.nativeLineHeight = false;
        compare(window.popup.Theme.nativeLineHeight, false);
        compare(window.popupContent.Theme.nativeLineHeight, false);
        compare(window.popupContent.Theme.textTheme.bodyLarge.nativeLineHeight, false);
        compare(window.popupContent.Theme.textTheme.bodyLarge.pixelLineHeight, 24);
        window.pane.Theme.nativeLineHeight = undefined;
        compare(window.popupContent.Theme.nativeLineHeight, true);
        compare(window.popupContent.Theme.textTheme.bodyLarge.nativeLineHeight, apple);
        if (apple)
            verify(window.popupContent.Theme.textTheme.bodyLarge.pixelLineHeight !== 24);
        window.popup.close();
    }

    // TextScaler.linear asserts a factor of at least 0 (flutter 3.47.9:
    // painting/text_scaler.dart:79): such a value is refused with a warning
    function test_textScaleRefusesValues() {
        const tree = createTree();
        tree.Theme.textScale = 1.5;
        for (const value of [-1, NaN, Infinity]) {
            ignoreWarning(/textScale/);
            tree.Theme.textScale = value;
            compare(tree.Theme.textScale, 1.5, String(value));
        }
        tree.Theme.textScale = 0;
        compare(tree.Theme.textScale, 0);
    }

    // A popup takes the text scale of its parent item, also a change while it is open
    function test_textScaleOfAPopup() {
        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.textScale = 1.3;
        window.popup.open();
        compare(window.popup.Theme.textScale, 1.3);
        compare(window.popupContent.Theme.textScale, 1.3);
        compare(window.popupContent.Theme.textTheme.bodyMedium.font.pixelSize, 18);

        window.pane.Theme.textScale = 2;
        compare(window.popup.Theme.textScale, 2);
        compare(window.popupContent.Theme.textScale, 2);
        compare(window.popupContent.Theme.textTheme.bodyMedium.font.pixelSize, 28);
        window.pane.Theme.textScale = undefined;
        compare(window.popupContent.Theme.textScale, 1.3);
        window.popup.close();
    }

    // A scale above Theme.maximumTextScale (100) is refused with a warning, as a negative one is
    function test_textScaleMaximum() {
        const tree = createTree();
        tree.Theme.textScale = 1.5;
        for (const value of [100.5, 1e9, 1e300]) {
            ignoreWarning(/textScale/);
            tree.Theme.textScale = value;
            compare(tree.Theme.textScale, 1.5, String(value));
        }
        tree.Theme.textScale = 100;
        compare(tree.Theme.textScale, 100);
        compare(tree.grandchild.Theme.textTheme.bodyMedium.font.pixelSize, 1400);
    }

    // A popup that sets its own text scale keeps it whatever its parent item's becomes, and
    // takes the parent's other inputs all the same
    function test_popupKeepsItsOwnTextScale() {
        const window = createTemporaryObject(ownScaleComponent, testCase) as OwnScaleWindow;
        verify(window);
        window.popup.open();
        compare(window.popupContent.Theme.textScale, 0.9);
        window.pane.Theme.textScale = 2;
        window.Theme.textScale = 1.3;
        compare(window.popup.Theme.textScale, 0.9);
        compare(window.popupContent.Theme.textScale, 0.9);
        compare(window.popupContent.Theme.textTheme.bodyMedium.font.pixelSize, 13); // 12.6
        window.pane.Theme.platform = Theme.Android;
        compare(window.popupContent.Theme.platform, Theme.Android);
        compare(window.popupContent.Theme.textScale, 0.9);
        window.pane.Theme.textScale = undefined;
        compare(window.popupContent.Theme.textScale, 0.9);
        window.popup.close();
    }

    // A popup hears of its parent item's inputs once per change, and not at all without one: a
    // value set again, or a change on an item it does not follow
    function test_popupHearsOncePerChange() {
        const window = createTemporaryObject(windowComponent, testCase) as PopupWindow;
        verify(window);
        window.Theme.platform = Theme.Android;
        window.popup.open();
        const theme = window.popup.Theme;
        popupScaleSpy.target = theme;
        popupTextThemeSpy.target = theme;
        popupDensitySpy.target = theme;
        popupPlatformSpy.target = theme;

        window.pane.Theme.textScale = 1.3;
        compare(popupScaleSpy.count, 1);
        compare(popupTextThemeSpy.count, 1);
        compare(popupDensitySpy.count, 0);
        window.pane.Theme.textScale = 1.3;
        compare(popupScaleSpy.count, 1);
        compare(popupTextThemeSpy.count, 1);

        // Android's standard density is what the popup has: set on the parent, it changes
        // nothing in the popup, but holds there when the platform changes
        window.pane.Theme.visualDensity = "standard";
        compare(popupDensitySpy.count, 0);
        window.pane.Theme.platform = Theme.MacOS;
        compare(popupPlatformSpy.count, 1);
        compare(popupDensitySpy.count, 0);
        compare(theme.visualDensity.vertical, 0);
        window.pane.Theme.visualDensity = "compact";
        compare(popupDensitySpy.count, 1);
        window.pane.Theme.visualDensity = "compact";
        compare(popupDensitySpy.count, 1);

        // an item the popup does not follow
        const other = createTree();
        other.Theme.textScale = 3;
        other.Theme.platform = Theme.Windows;
        compare(popupScaleSpy.count, 1);
        compare(popupTextThemeSpy.count, 2); // the platform's family: macOS
        compare(popupPlatformSpy.count, 1);
        compare(popupDensitySpy.count, 1);
        window.popup.close();
        popupScaleSpy.target = null;
        popupTextThemeSpy.target = null;
        popupDensitySpy.target = null;
        popupPlatformSpy.target = null;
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

    Component {
        id: ownScaleComponent

        OwnScaleWindow {}
    }

    SignalSpy {
        id: popupScaleSpy

        signalName: "textScaleChanged"
    }

    SignalSpy {
        id: popupTextThemeSpy

        signalName: "textThemeChanged"
    }

    SignalSpy {
        id: popupDensitySpy

        signalName: "visualDensityChanged"
    }

    SignalSpy {
        id: popupPlatformSpy

        signalName: "platformChanged"
    }

    SignalSpy {
        id: textScaleSpy

        signalName: "textScaleChanged"
    }

    SignalSpy {
        id: nativeTrackingSpy

        signalName: "nativeTrackingChanged"
    }

    SignalSpy {
        id: nativeLineHeightSpy

        signalName: "nativeLineHeightChanged"
    }

    SignalSpy {
        id: tooltipsSpy

        signalName: "tooltipsChanged"
    }

    SignalSpy {
        id: darkSpy

        signalName: "darkChanged"
    }
}
