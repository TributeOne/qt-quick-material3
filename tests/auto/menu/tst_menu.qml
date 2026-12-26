// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Templates as T
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's Menu, MenuItem and MenuSeparator: sizes and places against the measure
// files of the original (tools/golden/reference/popup_menu), colors, the rule of the
// width, the margins, hidden entries, entries that come and go, keys and accessibility.
// The opening and the closing at moments are in tst_menuanimation.cpp, the barrier in
// tst_menumodal.qml, the pixels of the hover layer (a shader, real window only) in
// tst_menupixels.qml.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. The state is watched from the start of each test; a
    // test that presses or types calls skipIfActivationLost() after it, before what it
    // asserts about it. Offscreen the application stays active.
    property bool activationLost: false

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    // The scene of the reference: 240 x 240, a button's box at 16, 16
    // (tools/golden/lib/scenes/popup_menu.dart). The anchor stands in for the button: the
    // menu is aligned to the button's layout box, which is 40 x 40 on macOS and, with the
    // padded tap target, 48 x 48 on iOS (popup_menu.dart:1708-1714).
    component TestScene: Item {
        id: sceneRoot

        property int platform: Theme.MacOS
        property int brightness: Theme.Light
        // the window's own item, with the overlay of its popups: what is grabbed
        readonly property Item root: sceneRoot.Window.contentItem

        property alias anchor: anchorItem
        property alias menu: sceneMenu
        property alias first: item0
        property alias second: item1
        property alias third: item2
        property alias dividerMenu: sceneDividerMenu
        property alias divider: separator
        property alias afterDivider: afterDividerItem
        property alias freeSeparator: standalone
        property alias longMenu: scrolling

        anchors.fill: parent
        Theme.platform: sceneRoot.platform
        Theme.brightness: sceneRoot.brightness
        Theme.fontFamily: roboto.name

        Rectangle {
            anchors.fill: parent
            color: "white"
        }

        Item {
            id: anchorItem

            x: 16
            y: 16
            width: sceneRoot.Theme.tapTargetSize === Theme.Padded ? 48 : 40
            height: width
        }

        ColumnLayout {
            x: 140
            y: 200
            width: 80

            MenuSeparator {
                id: standalone

                Layout.fillWidth: true
            }
        }

        // A popup takes its theme from its parent item (docs/decisions/0017): the menu has
        // the scene's
        Menu {
            id: sceneMenu

            MenuItem {
                id: item0

                text: "Item 1"
            }

            MenuItem {
                id: item1

                text: "Item 2"
            }

            MenuItem {
                id: item2

                text: "Item 3"
                enabled: false
            }
        }

        // A popup takes its theme from its parent item (docs/decisions/0017): the menu has
        // the scene's
        Menu {
            id: sceneDividerMenu

            MenuItem {
                text: "Item 1"
            }

            MenuItem {
                text: "Item 2"
            }

            MenuSeparator {
                id: separator
            }

            MenuItem {
                id: afterDividerItem

                text: "Item 3"
                enabled: false
            }
        }

        // A popup takes its theme from its parent item (docs/decisions/0017): the menu has
        // the scene's
        Menu {
            id: scrolling

            Repeater {
                model: 12

                MenuItem {
                    required property int index

                    text: "Entry " + index
                }
            }
        }
    }

    function createScene(platform: int, brightness: int): TestScene {
        const scene = createTemporaryObject(sceneComponent, testCase, {
            platform: platform,
            brightness: brightness
        }) as TestScene;
        verify(scene);
        waitForRendering(scene);
        return scene;
    }

    // Keys go to the window of the test, which has to be the active one for that. Under
    // the offscreen platform there is no desktop whose focus it would take, so the test
    // activates its window there itself; in a real window it never does.
    function needKeys() {
        const window = testCase.Window.window;
        if (!window.active && Qt.platform.pluginName === "offscreen") {
            window.requestActivate();
            tryCompare(window, "active", true);
        }
        if (!window.active)
            skip("A real window that is not the active one of the desktop: no keys reach it");
    }

    function openSettled(menu: Menu, parent: Item, x: real, y: real) {
        menu.popup(parent, x, y);
        tryCompare(menu, "opened", true);
    }

    // The rectangle of an item in the window
    function sceneRect(item: Item): rect {
        return item.mapToItem(null, 0, 0, item.width, item.height);
    }

    function compareRect(actual: rect, x: real, y: real, width: real, height: real, what: string) {
        fuzzyCompare(actual.x, x, 0.001, what + " x");
        fuzzyCompare(actual.y, y, 0.001, what + " y");
        fuzzyCompare(actual.width, width, 0.001, what + " width");
        fuzzyCompare(actual.height, height, 0.001, what + " height");
    }

    // A binding to the menu's motion time. qmllint (Qt 6.11.3) checks no member read from a
    // value an arrow function captures, so the arrow only passes the menu on
    // (CONTRIBUTING, QML)
    function motionTimeBinding(menu: Menu): var {
        return Qt.binding(() => testCase.motionTimeOf(menu));
    }

    function motionTimeOf(menu: Menu): real {
        return menu.motionTime;
    }

    function platforms(): var {
        return [
            {
                tag: "macos",
                platform: Theme.MacOS
            },
            {
                tag: "ios",
                platform: Theme.IOS
            }
        ];
    }

    function test_openMenuAgainstTheReference_data(): var {
        return platforms();
    }

    // tools/golden/reference/popup_menu/menu.open.macos.light.json and
    // menu.open.ios.light.json: the same numbers on both platforms
    function test_openMenuAgainstTheReference(data: var) {
        const scene = createScene(data.platform, Theme.Light);
        openSettled(scene.menu, scene.anchor, 0, 0);

        compareRect(sceneRect(scene.menu.background), 16, 16, 112, 160, "container");
        const entries = [scene.first, scene.second, scene.third];
        for (let i = 0; i < 3; ++i) {
            compare(scene.menu.itemAt(i), entries[i]);
            compareRect(sceneRect(entries[i]), 16, 24 + 48 * i, 112, 48, "item_" + i);
            const label = sceneRect(entries[i].labelItem);
            fuzzyCompare(label.x, 28, 0.001, "label_" + i + " x");
            fuzzyCompare(label.y, 38 + 48 * i, 0.001, "label_" + i + " y");
            fuzzyCompare(label.height, 20, 0.001, "label_" + i + " height");
            // the reference has 40.344 with its Roboto; Qt keeps letter spacing in 64ths
            // of a pixel (typography/textstyle.h)
            fuzzyCompare(label.width, 40.344, 0.1, "label_" + i + " width");
        }
    }

    function test_dividerMenuAgainstTheReference_data(): var {
        return platforms();
    }

    // tools/golden/reference/popup_menu/divider.open.macos.light.json and
    // divider.open.ios.light.json
    function test_dividerMenuAgainstTheReference(data: var) {
        const scene = createScene(data.platform, Theme.Light);
        openSettled(scene.dividerMenu, scene.anchor, 0, 0);

        compareRect(sceneRect(scene.dividerMenu.background), 16, 16, 112, 176, "container");
        compareRect(sceneRect(scene.dividerMenu.itemAt(0)), 16, 24, 112, 48, "item_0");
        compareRect(sceneRect(scene.dividerMenu.itemAt(1)), 16, 72, 112, 48, "item_1");
        compareRect(sceneRect(scene.divider), 16, 120, 112, 16, "the divider's entry");
        compareRect(sceneRect(scene.divider.dividerItem), 16, 127.5, 112, 1, "divider");
        compareRect(sceneRect(scene.afterDivider), 16, 136, 112, 48, "item_2");
        const label = sceneRect(scene.afterDivider.labelItem);
        fuzzyCompare(label.x, 28, 0.001);
        fuzzyCompare(label.y, 150, 0.001);
        fuzzyCompare(label.height, 20, 0.001);
    }

    function test_theItemHasNoDensity() {
        // 48 on the compact macOS as on iOS (popup_menu.dart:289; no visualDensity in
        // popup_menu.dart)
        const mac = createScene(Theme.MacOS, Theme.Light);
        compare(mac.Theme.visualDensity.vertical, -2);
        compare(mac.first.implicitHeight, 48);
        const ios = createScene(Theme.IOS, Theme.Light);
        compare(ios.Theme.visualDensity.vertical, 0);
        compare(ios.first.implicitHeight, 48);
    }

    function test_implicitSizesOfAnEntry() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        // an entry has the theme of its menu's parent item, the scene, before the menu opens
        // too (docs/decisions/0017); opened for the layout of the entries
        openSettled(scene.dividerMenu, scene.anchor, 0, 0);
        const item = scene.dividerMenu.itemAt(0) as MenuItem;
        // what an app builds an implicit width of its own from
        compare(item.implicitBackgroundWidth, 0);
        compare(item.implicitBackgroundHeight, 48);
        fuzzyCompare(item.implicitContentWidth, 40.344, 0.1);
        compare(item.implicitContentHeight, 20);
        compare(item.leftPadding, 12); // popup_menu_defaults_m3.g.dart:50
        compare(item.rightPadding, 12);
        compare(item.topPadding, 0);
        compare(item.bottomPadding, 0);
        compare(item.implicitWidth, item.implicitContentWidth + 24);
        // labelLarge (typography_defaults_m3.g.dart:102-110)
        compare(item.font.pixelSize, 14);
        compare(item.font.weight, Font.Medium);
        // 0.1, which Qt keeps in 64ths of a pixel (typography/textstyle.h)
        fuzzyCompare(item.font.letterSpacing, 0.1, 1 / 64);
        compare((item.labelItem as Label).font, item.font);
        // the separator: 16 high, no width of its own (popup_menu.dart:46)
        compare(scene.divider.implicitHeight, 16);
        compare(scene.divider.implicitWidth, 0);
    }

    function test_colors_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                surface: "#f3edf7",
                label: "#1d1b20",
                line: "#cac4d0"
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                surface: "#211f26",
                label: "#e6e0e9",
                line: "#49454f"
            }
        ];
    }

    // surfaceContainer, onSurface and outlineVariant of the baseline schemes
    // (popup_menu_defaults_m3.g.dart:23-31, divider_defaults_m3.g.dart:17); the surface
    // is also what the reference pictures menu.open.macos.light.png and .dark.png show
    function test_colors(data: var) {
        const scene = createScene(Theme.MacOS, data.brightness);
        openSettled(scene.dividerMenu, scene.anchor, 0, 0);
        const scheme = scene.Theme.colorScheme;
        verify(Qt.colorEqual(scheme.surfaceContainer, data.surface), "surfaceContainer " + scheme.surfaceContainer);
        verify(Qt.colorEqual(scheme.onSurface, data.label), "onSurface " + scheme.onSurface);
        verify(Qt.colorEqual(scheme.outlineVariant, data.line), "outlineVariant " + scheme.outlineVariant);

        const enabledLabel = (scene.dividerMenu.itemAt(0) as MenuItem).labelItem as Label;
        verify(Qt.colorEqual(enabledLabel.color, data.label), "label " + enabledLabel.color);
        // disabled: onSurface at 0.38 (popup_menu_defaults_m3.g.dart:23-24)
        const disabledLabel = scene.afterDivider.labelItem as Label;
        tryVerify(() => String(disabledLabel.color) === String(Qt.alpha(scheme.onSurface, 0.38)), 1000, "disabled label " + disabledLabel.color);
        fuzzyCompare(disabledLabel.color.a, 0.38, 0.002);
        const line = scene.divider.dividerItem as Rectangle;
        verify(Qt.colorEqual(line.color, data.line), "line " + line.color);

        // the pixels: the surface, clear of the entries' texts, across all of the
        // container and no farther
        const image = grabImage(scene.root);
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 16 + 100, 16 + 4), data.surface), "surface pixel " + Pixels.at(image, scene.root, 116, 20));
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 16 + 100, 16 + 60), data.surface), "entry pixel " + Pixels.at(image, scene.root, 116, 76));
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 16, 16 + 30), data.surface), "left edge " + Pixels.at(image, scene.root, 16, 46));
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 16 + 111, 16 + 30), data.surface), "right edge " + Pixels.at(image, scene.root, 127, 46));
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 16 + 100, 16 + 175), data.surface), "lower edge " + Pixels.at(image, scene.root, 116, 191));
        verify(!Qt.colorEqual(Pixels.at(image, scene.root, 16 + 112, 16 + 30), data.surface), "beside " + Pixels.at(image, scene.root, 128, 46));
        verify(!Qt.colorEqual(Pixels.at(image, scene.root, 16 + 100, 16 + 176), data.surface), "below " + Pixels.at(image, scene.root, 116, 192));
        // the corner of the radius 4 (popup_menu_defaults_m3.g.dart:40-41): the pixel in
        // the corner lies outside the circle, the one diagonally next to it inside
        verify(!Qt.colorEqual(Pixels.at(image, scene.root, 16, 16), data.surface), "corner " + Pixels.at(image, scene.root, 16, 16));
        verify(Qt.colorEqual(Pixels.at(image, scene.root, 18, 18), data.surface), "inside the corner " + Pixels.at(image, scene.root, 18, 18));
    }

    function test_hoveredEntryShowsFourPercent_data(): var {
        return [
            {
                tag: "light",
                brightness: Theme.Light
            },
            {
                tag: "dark",
                brightness: Theme.Dark
            }
        ];
    }

    // The state item_hovered of the reference: the mouse on the middle of the second
    // entry, which the capture program reaches as an item of the window
    // (tools/compare/README.md, pointerTarget)
    function test_hoveredEntryShowsFourPercent(data: var) {
        const scene = createScene(Theme.MacOS, data.brightness);
        openSettled(scene.menu, scene.anchor, 0, 0);
        const entry = scene.menu.itemAt(1) as MenuItem;
        // an ordinary item of the window, below its overlay
        compare(entry.Window.window, testCase.Window.window);
        verify(entry.hoverEnabled);
        const center = entry.mapToItem(scene.root, entry.width / 2, entry.height / 2);
        compare(center, Qt.point(72, 96));
        mouseMove(scene.root, center.x - 1, center.y);
        mouseMove(scene.root, center.x, center.y);
        tryCompare(entry, "hovered", true);
        compare(scene.first.hovered, false);
        // hover makes the entry the current one, and shows no focus by that
        compare(scene.menu.currentIndex, 1);
        compare(entry.highlighted, true);
        compare(entry.visualFocus, false);

        const layer = hoverLayerOf(entry);
        compare(layer.hovered, true);
        verify(Qt.colorEqual(layer.color, scene.brightness === Theme.Dark ? "white" : "black"));
        compare(layer.hoverOpacity, 0.04); // theme_data.dart:564
        compare(layer.focusOpacity, 0.12); // theme_data.dart:563
        compare(layer.width, 112);
        compare(layer.height, 48);
        compare(hoverLayerOf(scene.first).hovered, false);

        // a disabled entry shows no layer under the mouse
        mouseMove(scene.root, 72, 144);
        tryCompare(entry, "hovered", false);
        compare(layer.hovered, false);
    }

    // The two state layers of an entry: hover and focus, and pressed
    function layersOf(entry: MenuItem): list<StateLayer> {
        const layers = [];
        for (const child of entry.background.children) {
            if (child instanceof StateLayer)
                layers.push(child);
        }
        return layers;
    }

    function hoverLayerOf(entry: MenuItem): StateLayer {
        return layersOf(entry)[0];
    }

    function pressLayerOf(entry: MenuItem): StateLayer {
        return layersOf(entry)[1];
    }

    // A touch on an entry presses it and shows no hover layer: only the pressed one
    function test_touchShowsNoHover() {
        const scene = createScene(Theme.IOS, Theme.Light);
        openSettled(scene.menu, scene.anchor, 0, 0);
        const entry = scene.second;
        compare(layersOf(entry).length, 2);
        const hoverLayer = hoverLayerOf(entry);
        const pressLayer = pressLayerOf(entry);
        // highlightColor 0x66BCBCBC and splashColor 0x66C8C8C8 (theme_data.dart:597-598),
        // each at its own alpha
        verify(Qt.colorEqual(pressLayer.color, "#66bcbcbc"));
        verify(Qt.colorEqual(pressLayer.rippleColor, "#66c8c8c8"));
        compare(pressLayer.pressedOpacity, 1);
        const touch = touchEvent(scene.root);
        touch.press(0, scene.root, 72, 96).commit();
        testCase.skipIfActivationLost();
        compare(entry.down, true);
        compare(pressLayer.pressed, true);
        compare(hoverLayer.hovered, false);
        touch.move(0, scene.root, 74, 98).commit();
        compare(hoverLayer.hovered, false);
        // leaves the entry: the press is given up
        touch.move(0, scene.root, 300, 300).commit();
        touch.release(0, scene.root, 300, 300).commit();
        testCase.skipIfActivationLost();
        compare(hoverLayer.hovered, false);
        compare(pressLayer.pressed, false);
        // and a mouse shows it, on iOS as well
        mouseMove(scene.root, 71, 96);
        mouseMove(scene.root, 72, 96);
        tryCompare(entry, "hovered", true);
        compare(hoverLayer.hovered, true);
    }

    // Only the two of the three layers that are meant show: a current entry that is
    // neither hovered nor reached by the keys draws nothing. popup() with an item makes
    // it the current one and gives it the focus with the reason Qt.OtherFocusReason, which
    // is no visual focus (Qt 6.11.3, found by this test): the entry shows no focus layer,
    // as the source shows none for its initialValue's entry (popup_menu.dart:754-757
    // highlights it only, which is not ported).
    function test_currentEntryAloneShowsNothing() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        const menu = scene.menu;
        menu.popup(scene.anchor, 0, 0, scene.second);
        compare(menu.currentIndex, 1);
        compare(scene.second.activeFocus, true);
        compare(scene.second.focusReason, Qt.OtherFocusReason);
        compare(scene.second.visualFocus, false);
        tryCompare(menu, "opened", true);
        compare(scene.second.highlighted, true);
        compare(scene.second.hovered, false);
        compare(scene.second.visualFocus, false);
        compare(hoverLayerOf(scene.second).hovered, false);
        compare(hoverLayerOf(scene.second).focused, false);
        menu.close();
        tryCompare(menu, "visible", false);

        // reached by hover and left again: still the current one, and nothing shows
        menu.popup(scene.anchor, 0, 0);
        tryCompare(menu, "opened", true);
        mouseMove(scene.root, 71, 48);
        mouseMove(scene.root, 72, 48);
        tryCompare(scene.first, "hovered", true);
        compare(menu.currentIndex, 0);
        compare(scene.first.activeFocus, true);
        compare(scene.first.focusReason, Qt.OtherFocusReason);
        compare(scene.first.visualFocus, false);
        compare(hoverLayerOf(scene.first).hovered, true);
        mouseMove(scene.root, 300, 300);
        tryCompare(scene.first, "hovered", false);
        compare(menu.currentIndex, 0);
        compare(scene.first.highlighted, true);
        compare(scene.first.visualFocus, false);
        compare(hoverLayerOf(scene.first).hovered, false);
        compare(hoverLayerOf(scene.first).focused, false);
    }

    function test_width_data(): var {
        return [
            {
                tag: "short",
                text: "A",
                width: 112
            },
            {
                tag: "one step more",
                // as wide as the text and 24, rounded up to a multiple of 56
                text: "A label of some length",
                width: -1
            },
            {
                tag: "longest",
                text: "A label that is far too long for a menu, whatever the menu is for",
                width: 280
            }
        ];
    }

    // popup_menu.dart:47-49, 772-777
    function test_width(data: var) {
        const scene = createScene(Theme.MacOS, Theme.Light);
        scene.first.text = data.text;
        openSettled(scene.menu, scene.anchor, 0, 0);
        const asked = Math.max(scene.first.implicitWidth, scene.second.implicitWidth, scene.third.implicitWidth);
        const expected = Math.min(280, Math.max(112, Math.ceil(asked / 56) * 56));
        if (data.width > 0)
            compare(expected, data.width);
        else
            verify(expected > 112 && expected < 280, "the text of the test is " + asked + " wide");
        compare(scene.menu.width, expected);
        compare(scene.menu.implicitWidth, expected);
        compare(scene.menu.background.width, expected);
        compare(scene.first.width, expected);
        compare(scene.third.width, expected);
    }

    // A text wider than the widest menu is broken into lines, and its entry grows
    // (popup_menu.dart:444-445)
    function test_longLabelWraps() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        scene.first.text = "A label that is far too long for a menu, whatever the menu is for";
        openSettled(scene.menu, scene.anchor, 0, 0);
        const label = scene.first.labelItem as Label;
        compare(label.width, 280 - 24);
        verify(label.lineCount >= 2);
        compare(label.height, 20 * label.lineCount);
        compare(scene.first.height, Math.max(48, label.height));
        compare(scene.second.y, scene.first.height);
        // two lines fit into 48; more make the entry higher
        scene.first.text = "A label that is far too long for a menu, whatever the menu is for, and that goes on and on to need a third line at the least";
        tryVerify(() => label.lineCount >= 3);
        compare(scene.first.height, 20 * label.lineCount);
        compare(sceneRect(label).y, sceneRect(scene.first).y);
    }

    // _kMenuScreenPadding: the menu is moved to stay 8 away from the window's edges
    // (popup_menu.dart:50, 908-925)
    function test_marginsAtTheEdges() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        compare(scene.menu.margins, 8);

        openSettled(scene.menu, scene, 360, 360);
        let box = sceneRect(scene.menu.background);
        compare(box.x, 400 - 8 - 112);
        compare(box.y, 400 - 8 - 160);
        scene.menu.close();
        tryCompare(scene.menu, "visible", false);

        openSettled(scene.menu, scene, -50, -50);
        box = sceneRect(scene.menu.background);
        compare(box.x, 8);
        compare(box.y, 8);
    }

    // Insets of the safe area, as a phone's window has them, on the overlay
    function setInsets(item: Item, left: real, top: real, right: real, bottom: real) {
        item.SafeArea.additionalMargins.left = left;
        item.SafeArea.additionalMargins.top = top;
        item.SafeArea.additionalMargins.right = right;
        item.SafeArea.additionalMargins.bottom = bottom;
    }

    // The padding of the window's MediaQuery is added to the 8 (popup_menu.dart:859-864,
    // 907-922); its bottom is what the keyboard leaves of the inset
    function test_safeArea() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        const menu = scene.menu;
        const overlay = menu.Overlay.overlay;
        try {
            setInsets(overlay, 20, 30, 10, 24);
            openSettled(menu, scene, 360, 360);
            let box = sceneRect(menu.background);
            compare(box.x, 400 - 10 - 8 - 112);
            compare(box.y, 400 - 24 - 8 - 160);
            ViewInsets.bottom = 14;
            compare(sceneRect(menu.background).y, 400 - 10 - 8 - 160);
            ViewInsets.bottom = 200;
            compare(sceneRect(menu.background).y, 400 - 8 - 160);
            ViewInsets.bottom = undefined;
            menu.close();
            tryCompare(menu, "visible", false);

            openSettled(menu, scene, -50, -50);
            box = sceneRect(menu.background);
            compare(box.x, 20 + 8);
            compare(box.y, 30 + 8);
            // an app's margins take the place of the 8; below 0 the menu goes to the
            // window's edges, which Qt keeps a menu inside of whatever its margins
            menu.margins = 0;
            compare(sceneRect(menu.background).x, 20);
            compare(sceneRect(menu.background).y, 30);
            menu.margins = -1;
            compare(sceneRect(menu.background).x, 0);
            compare(sceneRect(menu.background).y, 0);
            menu.close();
            tryCompare(menu, "visible", false);

            // a menu that is too high gets the room between the insets
            openSettled(scene.longMenu, scene.anchor, 0, 0);
            box = sceneRect(scene.longMenu.background);
            compare(box.y, 30 + 8);
            compare(box.height, 400 - 30 - 24 - 16);
        } finally {
            ViewInsets.bottom = undefined;
            setInsets(overlay, 0, 0, 0, 0);
        }
    }

    // A menu higher than the window is as high as fits between the margins, and its
    // entries scroll (popup_menu.dart:784-787, 859-864)
    function test_tooHighMenuScrolls() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        openSettled(scene.longMenu, scene.anchor, 0, 0);
        const menu = scene.longMenu;
        compare(menu.count, 12);
        compare(menu.implicitHeight, 12 * 48 + 16);
        compare(menu.y + scene.anchor.y, 8);
        compare(menu.height, 400 - 16);
        compare(menu.background.height, 400 - 16);
        const list = menu.contentItem as ListView;
        compare(list.interactive, true);
        compare(list.contentHeight, 12 * 48);
        // the short menu does not scroll
        compare((scene.menu.contentItem as ListView).interactive, false);

        // The padding of 8 above and below the entries is inside what scrolls
        // (SingleChildScrollView with the menu's padding, popup_menu.dart:784-787;
        // flutter 3.47.9: widgets/single_child_scroll_view.dart:250-252): the list is the
        // whole surface and clips there, the first entry is 8 below its top, and
        // scrolled to the end the last entry ends 8 above its bottom
        const surface = sceneRect(menu.background);
        compareRect(sceneRect(list), surface.x, surface.y, surface.width, surface.height, "list");
        verify(list.clip);
        compare(sceneRect(menu.itemAt(0)).y, surface.y + 8);
        // to the end by the wheel, as far as it goes
        for (let i = 0; i < 4; ++i)
            mouseWheel(list, list.width / 2, list.height / 2, 0, -1200);
        tryCompare(list, "moving", false);
        verify(list.atYEnd);
        const last = sceneRect(menu.itemAt(11));
        compare(last.y + last.height, surface.y + surface.height - 8);
    }

    // The arrow keys of the template, in a menu that scrolls: the current entry is
    // brought into view although the list has no current item of its own
    function test_keysKeepTheCurrentEntryInView() {
        needKeys();
        const scene = createScene(Theme.MacOS, Theme.Light);
        openSettled(scene.longMenu, scene.anchor, 0, 0);
        const menu = scene.longMenu;
        const list = menu.contentItem as ListView;
        compare(list.currentIndex, -1);
        // the padding above the first entry is in the list (Menu.qml)
        compare(list.contentY, -list.topMargin);
        for (let i = 0; i < 12; ++i) {
            keyClick(Qt.Key_Down);
            testCase.skipIfActivationLost();
            compare(menu.currentIndex, i);
            const entry = menu.itemAt(i);
            const top = entry.y - list.contentY;
            verify(top >= 0 && top + entry.height <= list.height, "entry " + i + " at " + top + " of " + list.height);
        }
        compare(list.contentY, 12 * 48 - list.height);
        compare(list.currentIndex, -1);
        for (let i = 10; i >= 0; --i) {
            keyClick(Qt.Key_Up);
            testCase.skipIfActivationLost();
            compare(menu.currentIndex, i);
            const top = menu.itemAt(i).y - list.contentY;
            verify(top >= 0 && top + 48 <= list.height, "entry " + i + " at " + top);
        }
        compare(list.contentY, 0);
    }

    // What the template does with keys; the style adds nothing
    function test_keys() {
        needKeys();
        const scene = createScene(Theme.MacOS, Theme.Light);
        const menu = scene.dividerMenu;
        let triggered = 0;
        (menu.itemAt(1) as MenuItem).triggered.connect(() => ++triggered);
        openSettled(menu, scene.anchor, 0, 0);
        // no entry is current after popup() without an item
        compare(menu.currentIndex, -1);
        verify(menu.activeFocus);

        keyClick(Qt.Key_Down);

        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 0);
        // the keys show the focus layer's state
        compare((menu.itemAt(0) as MenuItem).visualFocus, true);
        compare(hoverLayerOf(menu.itemAt(0) as MenuItem).focused, true);
        compare(hoverLayerOf(menu.itemAt(0) as MenuItem).hovered, false);
        keyClick(Qt.Key_Down);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 1);
        compare((menu.itemAt(0) as MenuItem).visualFocus, false);
        // the separator and the disabled entry are passed over, and there is no way
        // around the end
        keyClick(Qt.Key_Down);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 1);
        keyClick(Qt.Key_Up);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 0);
        keyClick(Qt.Key_Up);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 0);
        // Tab and Backtab go through the entries that are enabled, around the ends, and
        // never leave the menu, where the platform lets the tab key reach every control.
        // Where it reaches text fields and lists only, the default of macOS, they do
        // nothing.
        const tabReachesAll = Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls;
        keyClick(Qt.Key_Tab);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, tabReachesAll ? 1 : 0);
        keyClick(Qt.Key_Tab);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 0);
        keyClick(Qt.Key_Backtab);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, tabReachesAll ? 1 : 0);
        keyClick(Qt.Key_Backtab);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 0);
        compare(menu.opened, true);
        verify(menu.activeFocus);

        keyClick(Qt.Key_Down);

        testCase.skipIfActivationLost();
        keyClick(Qt.Key_Space);
        testCase.skipIfActivationLost();
        compare(triggered, 1);
        tryCompare(menu, "visible", false);

        for (const key of [Qt.Key_Return, Qt.Key_Enter]) {
            openSettled(menu, scene.anchor, 0, 0);
            compare(menu.currentIndex, -1);
            // nothing is current: nothing is triggered
            keyClick(key);
            testCase.skipIfActivationLost();
            compare(menu.opened, true);
            keyClick(Qt.Key_Down);
            testCase.skipIfActivationLost();
            keyClick(Qt.Key_Down);
            testCase.skipIfActivationLost();
            keyClick(key);
            testCase.skipIfActivationLost();
            tryCompare(menu, "visible", false);
        }
        compare(triggered, 3);
    }

    // Return and Enter trigger the entry that has the focus, as Space does: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348). Outside a
    // menu too, and in a menu once, which then closes.
    function test_returnAndEnterTriggerAnEntry() {
        needKeys();
        const scene = createScene(Theme.MacOS, Theme.Light);
        const alone = createTemporaryObject(itemComponent, scene.root) as MenuItem;
        verify(alone);
        triggeredSpy.target = alone;
        triggeredSpy.clear();
        alone.forceActiveFocus(Qt.TabFocusReason);
        verify(alone.activeFocus);
        keyClick(Qt.Key_Return);
        compare(triggeredSpy.count, 1, "Return outside a menu");
        keyClick(Qt.Key_Enter);
        compare(triggeredSpy.count, 2, "Enter outside a menu");
        alone.enabled = false;
        keyClick(Qt.Key_Return);
        compare(triggeredSpy.count, 2, "disabled");

        const menu = scene.menu;
        triggeredSpy.target = scene.first;
        triggeredSpy.clear();
        for (const key of [Qt.Key_Return, Qt.Key_Enter]) {
            openSettled(menu, scene.anchor, 0, 0);
            keyClick(Qt.Key_Down);
            testCase.skipIfActivationLost();
            verify(scene.first.activeFocus);
            keyClick(key);
            testCase.skipIfActivationLost();
            tryCompare(menu, "visible", false);
        }
        compare(triggeredSpy.count, 2, "in a menu");
    }

    // The template makes an entry with visible: false the current one all the same. An
    // app that hides an entry disables it too.
    function test_keysAndAHiddenEntry() {
        needKeys();
        const scene = createScene(Theme.MacOS, Theme.Light);
        const menu = scene.menu;
        scene.third.enabled = true;
        scene.second.visible = false;
        openSettled(menu, scene.anchor, 0, 0);
        keyClick(Qt.Key_Down);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 0);
        keyClick(Qt.Key_Down);
        testCase.skipIfActivationLost();
        // the hidden entry
        compare(menu.currentIndex, 1);
        keyClick(Qt.Key_Down);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 2);
        menu.close();
        tryCompare(menu, "visible", false);

        scene.second.enabled = false;
        openSettled(menu, scene.anchor, 0, 0);
        keyClick(Qt.Key_Down);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 0);
        keyClick(Qt.Key_Down);
        testCase.skipIfActivationLost();
        compare(menu.currentIndex, 2);
    }

    // An entry with visible: false is none of the menu's entries: not counted for the
    // animation, and its width is not the menu's
    function test_hiddenEntries() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        const menu = scene.menu;
        const entries = menu.contentItem as MenuEntries;
        compare(entries.entryCount, 3);

        scene.second.text = "An entry that is much wider than the two others are";
        scene.second.visible = false;
        scene.second.height = 0;
        openSettled(menu, scene.anchor, 0, 0);
        compare(entries.entryCount, 2);
        compare(menu.width, 112);
        compare(menu.height, 2 * 48 + 16);
        compare(scene.third.y, 48);
        // the entry after it has the second place
        compare(entries.entryOpacity(0), 1);
        entries.time = 0;
        compare(entries.entryOpacity(0), 0);
        // entry 1 of 2: over [2 / 3.5, 1] of the time (MenuMotion)
        entries.time = (2 + 0.75) / 3.5;
        fuzzyCompare(entries.entryOpacity(2), 0.5, 0.0001);
        fuzzyCompare(scene.third.opacity, 0.5, 0.0001);
        entries.time = testCase.motionTimeBinding(menu);

        // shown again while the menu is open
        scene.second.height = undefined;
        scene.second.visible = true;
        compare(entries.entryCount, 3);
        compare(menu.width, 280);
        menu.close();
        tryCompare(menu, "visible", false);
        // what was found is kept while the menu is closed
        compare(entries.entryCount, 3);
        compare(menu.implicitWidth, 280);
    }

    // A separator outside a menu is a plain line: opaque, as wide as its layout makes it
    function test_separatorOutsideAMenu() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        const separator = scene.freeSeparator;
        compare(separator.opacity, 1);
        compare(separator.width, 80);
        compare(separator.height, 16);
        compareRect(sceneRect(separator.dividerItem), 140, 207.5, 80, 1, "line");
        // and an entry outside a menu
        const item = createTemporaryObject(itemComponent, scene.root) as MenuItem;
        compare(item.opacity, 1);
        compare(item.height, 48);
    }

    // The surface grows from the upper left corner, in a mirrored layout and on demand
    // from the upper right one. The numbers of the moments are in tst_menuanimation.cpp.
    function test_growthEdge() {
        const scene = createScene(Theme.MacOS, Theme.Light);
        const menu = scene.menu;
        compare(menu.growsFromRight, false);
        openSettled(menu, scene.anchor, 0, 0);
        compare(menu.leftInset, 0);
        compare(menu.rightInset, 0);
        compare(menu.bottomInset, 0);
        menu.close();
        tryCompare(menu, "visible", false);
        // closed, the surface is nothing: all of the menu's width is inset, and its
        // height is the surface's (Menu.qml)
        compare(menu.rightInset, 112);
        compare(menu.leftInset, 0);
        compare(menu.bottomInset, 0);
        compare(menu.height, 0);

        menu.growsFromRight = true;
        compare(menu.rightInset, 0);
        compare(menu.leftInset, 112);

        // a mirrored layout: the popup takes it from its window when it opens
        menu.growsFromRight = Qt.binding(() => menu.mirrored);
        compare(menu.leftInset, 0);
        const overlay = T.Overlay.overlay;
        overlay.LayoutMirroring.enabled = true;
        overlay.LayoutMirroring.childrenInherit = true;
        openSettled(menu, scene.anchor, 0, 0);
        compare(menu.mirrored, true);
        compare(menu.growsFromRight, true);
        // the text of a mirrored entry is at the right
        const label = sceneRect(scene.first.labelItem);
        fuzzyCompare(label.x + label.width, 16 + 112 - 12, 0.001);
        menu.close();
        tryCompare(menu, "visible", false);
        compare(menu.leftInset, 112);
        compare(menu.rightInset, 0);
    }

    function cleanup() {
        const overlay = T.Overlay.overlay;
        if (overlay) {
            overlay.LayoutMirroring.enabled = false;
            overlay.LayoutMirroring.childrenInherit = false;
        }
    }

    // Entries that come and go while the menu is open, the way an app's Instantiator
    // adds and removes them
    function test_instantiatorWhileOpen() {
        // any warning fails, a "Binding loop" above all
        failOnWarning(/.*/);
        const scene = createScene(Theme.MacOS, Theme.Light);
        const menu = scene.menu;
        const entries = menu.contentItem as MenuEntries;
        const instantiator = createTemporaryObject(instantiatorComponent, scene.root, {
            menu: menu
        }) as EntrySource;
        openSettled(menu, scene.anchor, 0, 0);
        mouseMove(scene.root, 72, 95);
        mouseMove(scene.root, 72, 96);
        tryCompare(menu, "currentIndex", 1);

        instantiator.front = 2;
        compare(menu.count, 5);
        compare(entries.entryCount, 5);
        tryCompare(menu, "height", 5 * 48 + 16);
        compare((menu.itemAt(0) as MenuItem).text, "Front 0");
        compare(menu.itemAt(2), scene.first);
        // each entry knows its place
        for (let i = 0; i < menu.count; ++i)
            compare(menu.itemAt(i).ObjectModel.index, i);
        compare(menu.itemAt(0).width, menu.width);
        compare(menu.itemAt(0).opacity, 1);

        instantiator.back = 1;
        compare(menu.count, 6);
        compare((menu.itemAt(5) as MenuItem).text, "Back 0");

        instantiator.front = 0;
        compare(menu.count, 4);
        compare(menu.itemAt(0), scene.first);
        instantiator.back = 0;
        compare(menu.count, 3);
        compare(entries.entryCount, 3);
        tryCompare(menu, "height", 160);
        compare((menu.contentItem as ListView).currentIndex, -1);
        wait(50);
    }

    // The pointer of an earlier test must not lie on an entry of the next one
    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
        mouseMove(testCase, 395, 395);
    }

    name: "Menu"
    when: windowShown
    width: 400
    height: 400
    visible: true

    FontLoader {
        id: roboto

        // the font of the reference pictures; labelLarge is its Medium
        source: "../../../tools/golden/fonts/Roboto-Medium.ttf"
    }

    component EntrySource: Item {
        id: source

        required property Menu menu
        property int front: 0
        property int back: 0

        Instantiator {
            model: source.front

            delegate: MenuItem {
                required property int index

                text: "Front " + index
            }

            onObjectAdded: (index, object) => source.menu.insertItem(index, object as Item)
            onObjectRemoved: (index, object) => source.menu.removeItem(object as Item)
        }

        Instantiator {
            model: source.back

            delegate: MenuItem {
                required property int index

                text: "Back " + index
            }

            onObjectAdded: (index, object) => source.menu.addItem(object as Item)
            onObjectRemoved: (index, object) => source.menu.takeItem(source.menu.count - 1)
        }
    }

    SignalSpy {
        id: triggeredSpy

        signalName: "triggered"
    }

    Component {
        id: sceneComponent

        TestScene {}
    }

    Component {
        id: itemComponent

        MenuItem {
            text: "Alone"
        }
    }

    Component {
        id: instantiatorComponent

        EntrySource {}
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
