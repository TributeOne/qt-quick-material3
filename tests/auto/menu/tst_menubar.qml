// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// The style's MenuBar and MenuBarItem: sizes, colors, opening by a press, by a mouse while another
// menu is open and by the keys, in both reading directions. The numbers are the source's
// (menu_anchor.dart, generated/menu_defaults_m3.g.dart).
TestCase {
    id: testCase

    component TestScene: Item {
        id: sceneRoot

        property int platform: Theme.IOS
        property int brightness: Theme.Light
        property int variant: Theme.Material3
        property alias bar: menuBar
        property alias file: fileMenu
        property alias view: viewMenu
        property alias zoom: zoomMenu
        property alias help: helpMenu

        anchors.fill: parent
        Theme.platform: sceneRoot.platform
        Theme.brightness: sceneRoot.brightness
        Theme.styleVariant: sceneRoot.variant

        MenuBar {
            id: menuBar

            x: 20
            y: 20

            Menu {
                id: fileMenu

                title: "&File"

                MenuItem {
                    text: "New"
                }

                MenuItem {
                    text: "Open"
                }
            }

            Menu {
                id: viewMenu

                title: "&View"

                Menu {
                    id: zoomMenu

                    title: "Zoom"

                    MenuItem {
                        text: "In"
                    }
                }
            }

            Menu {
                id: helpMenu

                title: "Help"
                enabled: false

                MenuItem {
                    text: "About"
                }
            }
        }
    }

    Component {
        id: sceneComponent

        TestScene {}
    }

    Component {
        id: alwaysMoving

        Rectangle {
            x: 600
            y: 440
            width: 20
            height: 20
            color: "green"

            NumberAnimation on opacity {
                from: 0
                to: 1
                duration: 300
                loops: Animation.Infinite
            }
        }
    }

    Component {
        id: ownItems

        Row {
            id: ownRow

            property bool canOpen: false
            property alias declared: declaredItem
            property alias given: givenItem
            property alias declaredMenu: menuInIt
            property alias givenMenu: menuBesideIt

            MenuBarItem {
                id: declaredItem

                enabled: ownRow.canOpen
                menu: Menu {
                    id: menuInIt

                    MenuItem {
                        text: "One"
                    }
                }
            }

            MenuBarItem {
                id: givenItem

                enabled: ownRow.canOpen
            }

            Menu {
                id: menuBesideIt

                MenuItem {
                    text: "One"
                }
            }
        }
    }

    Component {
        id: movedMenu

        MenuAnchor {
            id: holder

            property Menu own: Menu {
                title: "Moved"

                MenuItem {
                    text: "One"
                }
            }

            x: 300
            y: 200
            menu: holder.own

            Item {
                width: 80
                height: 40
            }
        }
    }

    Component {
        id: focusScope

        FocusScope {}
    }

    Component {
        id: signalSpy

        SignalSpy {}
    }

    Component {
        id: scroller

        Flickable {
            width: 640
            height: 480
            contentHeight: 2000
        }
    }

    Component {
        id: pageOfABar

        Item {
            id: page

            property alias field: pageField
            property alias bar: pageBar
            property alias file: pageFile
            property alias view: pageView
            property alias zoom: pageZoom

            width: 640
            height: 480

            TextField {
                id: pageField

                y: 300
            }

            MenuBar {
                id: pageBar

                Menu {
                    id: pageFile

                    title: "File"

                    MenuItem {
                        text: "New"
                    }
                }

                Menu {
                    id: pageView

                    title: "View"

                    Menu {
                        id: pageZoom

                        title: "Zoom"

                        MenuItem {
                            text: "In"
                        }
                    }
                }
            }
        }
    }

    name: "MenuBar"
    when: windowShown
    width: 640
    height: 480
    visible: true

    property TestScene lastScene: null

    // As in tst_menuanchor.qml: no menu is open when its scene goes
    function cleanup() {
        for (const menu of [testCase.lastScene?.file ?? null, testCase.lastScene?.view ?? null]) {
            menu?.close();
            if (menu !== null)
                tryCompare(menu, "visible", false);
        }
    }

    function init() {
        failOnWarning(/TypeError|ReferenceError|[Bb]inding loop/);
        mouseMove(testCase, 630, 470);
    }

    function createScene(properties: var): TestScene {
        const scene = createTemporaryObject(sceneComponent, testCase, properties ?? {}) as TestScene;
        verify(scene);
        testCase.lastScene = scene;
        waitForRendering(scene);
        if (Qt.platform.pluginName === "cocoa")
            skip("Qt shows this menu bar in the bar of the system");
        return scene;
    }

    function box(item: Item): rect {
        return item.mapToItem(testCase, 0, 0, item.width, item.height);
    }

    // A Text keeps a color in 8 bits
    function isFaint(color: color, full: color): bool {
        return Math.abs(color.a - 0.38) < 1 / 255 && Qt.colorEqual(Qt.alpha(color, 1), full);
    }

    function itemAt(scene: TestScene, index: int): MenuBarItem {
        return scene.bar.itemAt(index) as MenuBarItem;
    }

    function test_sizes_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 48,
                least: 64,
                padding: 12
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 40,
                least: 56,
                padding: 8
            }
        ];
    }

    function test_sizes(data: var) {
        const scene = createScene({
            platform: data.platform
        });
        compare(scene.bar.height, data.height);
        const first = itemAt(scene, 0);
        compare(first.width, data.least);
        compare(first.leftPadding, data.padding);
        compare(box(first).x, 24);
        compare(box(itemAt(scene, 1)).x, 24 + data.least);
        compare((first.labelItem as Label).text, "File");
        compare(scene.bar.width, 8 + 3 * data.least);
    }

    function test_colors_data(): var {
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

    function test_colors(data: var) {
        const scene = createScene({
            brightness: data.brightness
        });
        const scheme = scene.Theme.colorScheme;
        verify(Qt.colorEqual((scene.bar.surfaceItem as Rectangle).color, scheme.surfaceContainer));
        compare((scene.bar.surfaceItem as Rectangle).radius, 4);
        verify(Qt.colorEqual((itemAt(scene, 0).labelItem as Label).color, scheme.onSurface));
        verify(isFaint((itemAt(scene, 2).labelItem as Label).color, scheme.onSurface));
    }

    function test_thePressAndTheMouse() {
        const scene = createScene({});
        // a mouse alone opens nothing
        mouseMove(itemAt(scene, 0), 10, 10);
        mouseMove(itemAt(scene, 0), 12, 10);
        compare(scene.file.visible, false);
        mouseClick(itemAt(scene, 0));
        tryCompare(scene.file, "visible", true);
        waitForRendering(testCase);
        const item = box(itemAt(scene, 0));
        const menu = box(scene.file.background);
        fuzzyCompare(menu.x, item.x, 0.01);
        fuzzyCompare(menu.y, item.y + item.height, 0.01);
        compare((scene.file as Menu).anchored, true);
        mouseMove(itemAt(scene, 1), 10, 10);
        mouseMove(itemAt(scene, 1), 12, 10);
        tryCompare(scene.view, "visible", true);
        tryCompare(scene.file, "visible", false);
        mouseClick(itemAt(scene, 1));
        tryCompare(scene.view, "visible", false);
    }

    function needKeys() {
        const window = testCase.Window.window;
        if (!window.active && Qt.platform.pluginName === "offscreen") {
            window.requestActivate();
            tryCompare(window, "active", true);
        }
        if (!window.active)
            skip("A real window that is not the active one of the desktop: no keys reach it");
    }

    // An entry that leaves the menu of the bar open (menu_anchor.dart:1098-1104)
    function test_closeOnActivate_data(): var {
        return [
            {
                tag: "mouse"
            },
            {
                tag: "finger"
            },
            {
                tag: "key"
            }
        ];
    }

    function test_closeOnActivate(data: var) {
        if (data.tag === "key")
            needKeys();
        const scene = createScene({});
        const entry = scene.file.itemAt(0) as MenuItem;
        entry.closeOnActivate = false;
        const choose = item => {
            if (data.tag === "mouse") {
                mouseClick(item);
            } else if (data.tag === "finger") {
                touchEvent(item).press(0).commit();
                touchEvent(item).release(0).commit();
            } else {
                scene.file.currentIndex = item === entry ? 0 : 1;
                keyClick(Qt.Key_Return);
            }
        };
        mouseClick(itemAt(scene, 0));
        tryCompare(scene.file, "opened", true);
        waitForRendering(testCase);
        choose(entry);
        wait(50);
        compare(scene.file.opened, true);
        choose(scene.file.itemAt(1));
        tryCompare(scene.file, "visible", false);
    }

    // The source's SubmenuButton without children is disabled (menu_anchor.dart:2130)
    function test_disabledItems() {
        const scene = createScene({});
        needKeys();
        const help = itemAt(scene, 2);
        compare(itemAt(scene, 0).enabled, true);
        compare(help.enabled, false);
        mouseClick(help);
        wait(50);
        compare(scene.help.visible, false);
        // the mouse and the keys pass over it
        mouseClick(itemAt(scene, 1));
        tryCompare(scene.view, "opened", true);
        mouseMove(help, 10, 10);
        mouseMove(help, 12, 10);
        wait(50);
        compare(scene.help.visible, false);
        compare(scene.view.visible, true);
        scene.view.currentIndex = -1;
        keyClick(Qt.Key_Right);
        tryCompare(scene.file, "opened", true);
        compare(scene.help.visible, false);
        tryCompare(scene.view, "visible", false);
        keyClick(Qt.Key_Left);
        tryCompare(scene.view, "opened", true);
        compare(scene.help.visible, false);
        keyClick(Qt.Key_Escape);
        tryCompare(scene.view, "visible", false);
        // empty is disabled too, and enabled again with an entry
        scene.help.enabled = true;
        compare(help.enabled, true);
        const about = scene.help.takeItem(0);
        compare(help.enabled, false);
        scene.help.addItem(about);
        compare(help.enabled, true);
    }

    // What an app says of an item's enabled holds while its menu has an entry, whichever of the two
    // came first
    function test_anItemOfTheApp_data(): var {
        return [
            {
                tag: "with its menu",
                given: false
            },
            {
                tag: "gets its menu later",
                given: true
            }
        ];
    }

    function test_anItemOfTheApp(data: var) {
        const row = createTemporaryObject(ownItems, testCase) as Row;
        const item = row[data.given ? "given" : "declared"] as MenuBarItem;
        const menu = row[data.given ? "givenMenu" : "declaredMenu"] as Menu;
        if (data.given)
            item.menu = menu;
        compare(item.enabled, false);
        row["canOpen"] = true;
        compare(item.enabled, true);
        const entry = menu.takeItem(0);
        compare(item.enabled, false);
        row["canOpen"] = false;
        row["canOpen"] = true;
        compare(item.enabled, false);
        menu.addItem(entry);
        compare(item.enabled, true);
        menu.enabled = false;
        compare(item.enabled, false);
        menu.enabled = true;
        compare(item.enabled, true);
        row["canOpen"] = false;
        compare(item.enabled, false);
    }

    // What an app writes while the menu is empty counts once it has an entry
    function test_writtenWhileEmpty() {
        const scene = createScene({});
        const item = itemAt(scene, 0);
        const first = scene.file.takeItem(0);
        const second = scene.file.takeItem(0);
        compare(item.enabled, false);
        item.enabled = false;
        scene.file.addItem(first);
        compare(item.enabled, false);
        item.enabled = true;
        compare(item.enabled, true);
        const again = scene.file.takeItem(0);
        compare(item.enabled, false);
        item.enabled = true;
        scene.file.addItem(again);
        compare(item.enabled, true);
        scene.file.addItem(second);
        compare(item.enabled, true);
    }

    // An item whose menu changes while its bar is disabled is not left disabled by that
    function test_aDisabledBar() {
        const scene = createScene({});
        const item = itemAt(scene, 2);
        scene.help.enabled = true;
        scene.bar.enabled = false;
        compare(item.enabled, false);
        const entry = scene.help.takeItem(0);
        scene.bar.enabled = true;
        compare(item.enabled, false);
        scene.bar.enabled = false;
        scene.help.addItem(entry);
        scene.bar.enabled = true;
        compare(item.enabled, true);
    }

    // The point at which an anchor opened a menu is not the bar's
    function test_aMenuThatAnAnchorHad() {
        const scene = createScene({});
        const holder = createTemporaryObject(movedMenu, testCase) as MenuAnchor;
        const menu = holder.menu;
        holder.openAt(5, 5);
        tryCompare(menu, "opened", true);
        holder.close();
        tryCompare(menu, "visible", false);
        holder.menu = null;
        scene.bar.addMenu(menu);
        waitForRendering(testCase);
        const item = itemAt(scene, 3);
        mouseClick(item);
        tryCompare(menu, "opened", true);
        waitForRendering(testCase);
        fuzzyCompare(box(menu.background).x, box(item).x, 0.01);
        fuzzyCompare(box(menu.background).y, box(item).y + item.height, 0.01);
        mouseClick(item);
        tryCompare(menu, "visible", false);
        scene.bar.takeMenu(3);
    }

    // A menu that still fades opens again
    function test_backToAFadingMenu() {
        const scene = createScene({
            variant: Theme.Material3Expressive
        });
        mouseClick(itemAt(scene, 0));
        tryCompare(scene.file, "opened", true);
        mouseMove(itemAt(scene, 1), 10, 10);
        tryCompare(scene.view, "visible", true);
        compare((scene.file as Menu).closing, true);
        mouseMove(itemAt(scene, 0), 10, 10);
        tryCompare(scene.file, "opened", true);
        tryCompare(scene.view, "visible", false);
        compare(scene.file.visible, true);
        // and by a press right after the one that closed it
        mouseClick(itemAt(scene, 0));
        compare((scene.file as Menu).closing, true);
        mouseClick(itemAt(scene, 0));
        tryCompare(scene.file, "opened", true);
        mouseClick(itemAt(scene, 0));
        tryCompare(scene.file, "visible", false);
    }

    function test_theKeys_data(): var {
        return [
            {
                tag: "left to right",
                mirrored: false,
                next: Qt.Key_Right,
                previous: Qt.Key_Left
            },
            {
                tag: "right to left",
                mirrored: true,
                next: Qt.Key_Left,
                previous: Qt.Key_Right
            }
        ];
    }

    function test_theKeys(data: var) {
        const scene = createScene({});
        needKeys();
        const overlay = scene.Overlay.overlay;
        overlay.LayoutMirroring.enabled = data.mirrored;
        overlay.LayoutMirroring.childrenInherit = data.mirrored;
        scene.LayoutMirroring.enabled = data.mirrored;
        scene.LayoutMirroring.childrenInherit = data.mirrored;
        waitForRendering(testCase);
        const first = box(itemAt(scene, 0));
        if (data.mirrored)
            fuzzyCompare(first.x + first.width, box(scene.bar).x + scene.bar.width - 4, 0.01);
        mouseClick(itemAt(scene, 0));
        tryCompare(scene.file, "opened", true);
        const menu = box(scene.file.background);
        fuzzyCompare(data.mirrored ? menu.x + menu.width : menu.x, data.mirrored ? first.x + first.width : first.x, 0.01);
        keyClick(data.next);
        tryCompare(scene.view, "opened", true);
        tryCompare(scene.file, "visible", false);
        // to the entry with the submenu, into it and out of it
        if (scene.view.currentIndex < 0)
            keyClick(Qt.Key_Down);
        compare(scene.view.currentIndex, 0);
        keyClick(data.next);
        tryCompare(scene.zoom, "currentIndex", 0);
        keyClick(data.previous);
        tryCompare(scene.zoom, "visible", false);
        compare(scene.view.visible, true);
        keyClick(data.previous);
        tryCompare(scene.file, "visible", true);
        keyClick(Qt.Key_Escape);
        tryCompare(scene.file, "visible", false);
        overlay.LayoutMirroring.enabled = false;
        overlay.LayoutMirroring.childrenInherit = false;
    }

    // A menu that is opened takes the focus to its item (menu_anchor.dart:2354-2362), which is seen
    // after a mouse and a key, and not after a finger (ink_well.dart:1185-1191)
    // The focus comes with the click of a mouse that is on the item: 0.08; with a key 0.1
    function test_theOverlayAfterAClick() {
        const scene = createScene({});
        needKeys();
        keyClick(Qt.Key_Shift);
        const file = itemAt(scene, 0);
        mouseMove(file, 10, 10);
        mouseMove(file, 12, 10);
        tryCompare(file, "hovered", true);
        mouseClick(file, 12, 10);
        tryCompare(scene.file, "opened", true);
        const ink = file.background as MenuPanelInk;
        compare(ink.focusShown, true);
        compare(ink.focusOpacity, 0.08);
        keyClick(Qt.Key_Right);
        tryCompare(scene.view, "opened", true);
        const next = itemAt(scene, 1).background as MenuPanelInk;
        compare(next.focusShown, true);
        compare(next.focusOpacity, 0.1);
    }

    function test_theFocusAfterAFinger_data(): var {
        return [
            {
                tag: "Material 3",
                variant: Theme.Material3
            },
            {
                tag: "Expressive",
                variant: Theme.Material3Expressive
            }
        ];
    }

    function test_theFocusAfterAFinger(data: var) {
        const scene = createScene({
            variant: data.variant
        });
        needKeys();
        const file = itemAt(scene, 0);
        const ink = file.background as MenuPanelInk;
        keyClick(Qt.Key_Shift);
        mouseClick(file);
        tryCompare(scene.file, "opened", true);
        compare(ink.focusShown, true);
        mouseClick(file);
        tryCompare(scene.file, "visible", false);

        const touch = touchEvent(file);
        touch.press(0, file).commit();
        touch.release(0, file).commit();
        tryCompare(scene.file, "opened", true);
        compare(ink.focused, true);
        compare(ink.focusShown, false);

        // the first key shows it where it goes
        keyClick(Qt.Key_Right);
        tryCompare(scene.view, "opened", true);
        const next = itemAt(scene, 1).background as MenuPanelInk;
        compare(PointerWatch.showsFocus, true);
        compare(next.focused, true);
        compare(next.focusShown, true);
        compare(ink.focusShown, false);
    }

    // The way of a finger from the middle of the first item (its lower edge with edge), in steps, and
    // whether the menu opens: within 18 px of the press also beside the item, past them never
    // again (flutter: gestures/recognizer.dart:662-668, 722-737). The last point of a way without
    // moves is only in the release.
    function test_aFingerThatLeaves_data(): var {
        return [
            {
                tag: "a tap",
                way: [[0, 0]],
                opens: true
            },
            {
                tag: "below the item",
                way: [[0, 30], [0, 100], [0, 280]],
                opens: false
            },
            {
                tag: "over the next item",
                way: [[30, 0], [70, 0]],
                opens: false
            },
            {
                tag: "back on the item",
                way: [[0, 30], [0, 100], [0, 30], [0, 0]],
                opens: false
            },
            {
                tag: "on the item, 20 px",
                way: [[10, 0], [20, 0]],
                opens: false
            },
            {
                tag: "on the item, 17 px",
                way: [[10, 0], [17, 0]],
                opens: true
            },
            {
                tag: "beside the item, 10 px",
                edge: true,
                way: [[0, 5], [0, 10]],
                opens: true
            },
            {
                tag: "lifted below the item",
                noMoves: true,
                way: [[0, 100]],
                opens: false
            }
        ];
    }

    function drag(x: real, y: real, way: var, noMoves: bool) {
        const touch = touchEvent(testCase);
        touch.press(0, testCase, x, y).commit();
        for (const step of noMoves ? [] : way) {
            wait(8);
            touch.move(0, testCase, x + step[0], y + step[1]).commit();
        }
        const last = way[way.length - 1];
        touch.release(0, testCase, x + last[0], y + last[1]).commit();
        wait(50);
    }

    function test_aFingerThatLeaves(data: var) {
        const scene = createScene({});
        const item = itemAt(scene, 0);
        const place = box(item);
        // 24 from the left edge: 20 px to the right are still on the item
        const x = place.x + 24;
        const y = place.y + (data.edge ? place.height - 4 : place.height / 2);
        drag(x, y, data.way, data.noMoves ?? false);
        compare(scene.file.visible, data.opens);
        compare(scene.view.visible, false);
        compare(item.enabled, true);
        compare(item.down, false);
        // and the next tap is one again
        if (!data.opens) {
            drag(x, y, [[0, 0]], false);
            tryCompare(scene.file, "opened", true);
        }
    }

    // An item that lets go of a finger is the same item: with its focus, and enabled throughout
    function test_aFingerThatLeavesTheFocus() {
        const scene = createScene({});
        needKeys();
        const item = itemAt(scene, 0);
        const place = box(item);
        item.forceActiveFocus();
        compare(item.activeFocus, true);
        const focus = createTemporaryObject(signalSpy, testCase, {
            target: item,
            signalName: "activeFocusChanged"
        });
        const enabled = createTemporaryObject(signalSpy, testCase, {
            target: item,
            signalName: "enabledChanged"
        });
        const canceled = createTemporaryObject(signalSpy, testCase, {
            target: item,
            signalName: "canceled"
        });
        drag(place.x + 24, place.y + place.height / 2, [[10, 0], [20, 0], [30, 0]], false);
        compare(canceled.count, 1);
        compare(scene.file.visible, false);
        compare(item.activeFocus, true);
        compare(focus.count, 0);
        compare(enabled.count, 0);
    }

    function test_aFingerThatLeavesAnOpenMenu_data(): var {
        return [
            {
                tag: "below the item",
                way: [[0, 30], [0, 100], [0, 280]]
            },
            {
                tag: "over the next item",
                way: [[30, 0], [70, 0]]
            },
            {
                tag: "back on the item",
                way: [[30, 0], [70, 0], [0, 0]]
            },
            {
                tag: "slowly over the next item, while something moves",
                way: [[30, 0], [70, 0], [70, 1], [70, 2], [70, 3], [70, 4]],
                busy: true
            },
            {
                tag: "slowly over the entries, while something moves",
                way: [[0, 30], [0, 60], [0, 61], [0, 62], [0, 63], [0, 64]],
                busy: true
            }
        ];
    }

    // The source leaves the menu open; a tap closes it. In a window that changes with each frame Qt
    // has the item under the finger hovered.
    function test_aFingerThatLeavesAnOpenMenu(data: var) {
        const scene = createScene({});
        if (data.busy)
            verify(createTemporaryObject(alwaysMoving, scene));
        const place = box(itemAt(scene, 0));
        const x = place.x + 24;
        const y = place.y + place.height / 2;
        drag(x, y, [[0, 0]], false);
        tryCompare(scene.file, "opened", true);
        const current = scene.file.currentIndex;
        drag(x, y, data.way, false);
        compare(scene.file.opened, true);
        compare(scene.file.currentIndex, current);
        compare(scene.view.visible, false);
        drag(x, y, [[0, 0]], false);
        tryCompare(scene.file, "visible", false);
    }

    // The template opens at the press of a mouse, and where it goes from there changes nothing until
    // it lifts; over the next item it then is a mouse that comes to one while a menu is open
    function test_aMouseThatLeaves_data(): var {
        return [
            {
                tag: "below the item",
                way: [[0, 30], [0, 100], [0, 280]],
                next: false
            },
            {
                tag: "over the next item",
                way: [[30, 0], [70, 0]],
                next: true
            },
            {
                tag: "back on the item",
                way: [[0, 30], [0, 100], [0, 0]],
                next: false
            }
        ];
    }

    function test_aMouseThatLeaves(data: var) {
        const scene = createScene({});
        const place = box(itemAt(scene, 0));
        const x = place.x + 24;
        const y = place.y + place.height / 2;
        mousePress(testCase, x, y);
        tryCompare(scene.file, "visible", true);
        for (const step of data.way) {
            mouseMove(testCase, x + step[0], y + step[1], 8, Qt.LeftButton);
            compare(scene.file.visible, true);
            compare(scene.view.visible, false);
        }
        const last = data.way[data.way.length - 1];
        mouseRelease(testCase, x + last[0], y + last[1]);
        if (data.next)
            mouseMove(testCase, x + last[0] + 2, y + last[1]);
        tryCompare(scene.view, "visible", data.next);
        tryCompare(scene.file, "visible", !data.next);
    }

    // A finger that goes down on an item scrolls the page of the bar, also with its first move
    function test_aFingerScrollsThePage() {
        createScene({}).visible = false;
        const flickable = createTemporaryObject(scroller, testCase) as Flickable;
        const page = createTemporaryObject(pageOfABar, flickable.contentItem);
        page.y = 300;
        waitForRendering(testCase);
        const place = box(page.bar.itemAt(0));
        drag(place.x + 24, place.y + 24, [[0, -30], [0, -60], [0, -90], [0, -120]], false);
        verify(flickable.contentY > 20, flickable.contentY);
        compare(page.file.visible, false);
    }

    // The keys through a bar with a submenu, and what is open and has the focus after each
    function walk(holder: Item): var {
        const page = createTemporaryObject(pageOfABar, holder);
        waitForRendering(testCase);
        const notes = [];
        const note = what => notes.push([what, page.field.activeFocus, page.bar.activeFocus, page.file.visible, page.view.visible, page.zoom.visible, page.file.currentIndex, page.view.currentIndex, page.zoom.currentIndex].join(" "));
        page.field.forceActiveFocus();
        note("before");
        mouseClick(page.bar.itemAt(0));
        tryCompare(page.file, "opened", true);
        note("a press");
        for (const key of [Qt.Key_Right, Qt.Key_Down, Qt.Key_Right, Qt.Key_Left, Qt.Key_Right, Qt.Key_Escape]) {
            keyClick(key);
            wait(50);
            note(key);
        }
        compare(page.file.visible || page.view.visible || page.zoom.visible, false);
        page.visible = false;
        return notes;
    }

    // A bar in a page with a focus scope of its own, such as one of a StackView: forceActiveFocus()
    // out of a popup tells the item of the page of a loss for a moment
    function test_inAFocusScope() {
        createScene({}).visible = false;
        needKeys();
        const expected = walk(testCase);
        // Right opens View, Down goes to its entry, Right into the submenu of that
        const after = (step, field) => expected[step].split(" ")[field];
        compare(after(2, 4), "true");
        compare(after(3, 7), "0");
        compare(after(4, 5), "true");
        const scope = createTemporaryObject(focusScope, testCase) as FocusScope;
        compare(walk(scope), expected);
    }

    // A finger and a wheel move a bar without room, a mouse with its button down does not (flutter
    // 3.47.9: widgets/scroll_configuration.dart:29-38, 120); a touchpad is in tst_menuscroll.cpp
    function test_whatScrollsIt() {
        const scene = createScene({});
        scene.bar.width = 120;
        waitForRendering(testCase);
        const row = scene.bar.contentItem as ListView;
        const start = row.contentX;
        const y = 20 + scene.bar.height / 2;
        const closed = () => compare(scene.file.visible || scene.view.visible, false);
        // on the first item: the press opens its menu
        mousePress(testCase, 80, y);
        for (let x = 75; x >= 25; x -= 5)
            mouseMove(testCase, x, y, 8);
        compare(row.contentX, start);
        mouseRelease(testCase, 25, y);
        wait(50);
        compare(row.contentX, start);
        scene.file.close();
        tryCompare(scene.file, "visible", false);

        mouseWheel(testCase, 60, y, -120, 0);
        tryVerify(() => row.contentX > start);
        row.cancelFlick();
        row.contentX = start;

        const touch = touchEvent(testCase);
        touch.press(0, testCase, 125, y).commit();
        for (let x = 120; x >= 40; x -= 5) {
            wait(8);
            touch.move(0, testCase, x, y).commit();
        }
        tryVerify(() => row.contentX > start + 20);
        touch.release(0, testCase, 40, y).commit();
        closed();
    }

    // The bar with room for the first item and a part of the second, whose right edge is at right()
    function narrow(): var {
        const scene = createScene({});
        scene.bar.width = 120;
        waitForRendering(testCase);
        const row = scene.bar.contentItem as ListView;
        compare(row.interactive, true);
        verify(row.contentWidth > row.width);
        const second = itemAt(scene, 1);
        const right = () => box(second).x + second.width;
        const end = box(scene.bar).x + scene.bar.width - 4;
        verify(right() > end + 10);
        return {
            scene: scene,
            row: row,
            start: row.contentX,
            second: second,
            right: right,
            end: end
        };
    }

    // A mouse that comes to an item that is cut, a press and a tap open its menu and leave the row
    // where it is. In the source they ask for the focus of the button and no more
    // (menu_anchor.dart:2266-2286; 2242-2251, 2352-2368), which scrolls nothing by itself (flutter
    // 3.41.7: widgets/focus_manager.dart:1153-1191).
    function test_scrollsWithoutRoom_data(): var {
        return [
            {
                tag: "a mouse that comes"
            },
            {
                tag: "a press"
            },
            {
                tag: "a tap"
            }
        ];
    }

    function test_scrollsWithoutRoom(data: var) {
        const at = narrow();
        if (data.tag === "a press") {
            mouseClick(at.second, 12, 10);
        } else if (data.tag === "a tap") {
            const touch = touchEvent(testCase);
            touch.press(0, at.second, 12, 10).commit();
            touch.release(0, at.second, 12, 10).commit();
        } else {
            mouseClick(itemAt(at.scene, 0));
            tryCompare(at.scene.file, "opened", true);
            mouseMove(at.second, 10, 10);
            mouseMove(at.second, 12, 10);
        }
        tryCompare(at.scene.view, "opened", true);
        waitForRendering(testCase, 100);
        compare(at.row.contentX, at.start);
    }

    // A step by a key brings its item into view (menu_anchor.dart:2467-2485; flutter 3.41.7:
    // widgets/focus_traversal.dart:205-220), also the one a mouse lies on
    function test_keysScrollWithoutRoom_data(): var {
        return [
            {
                tag: "with an open menu",
                open: true
            },
            {
                tag: "with the menus closed",
                open: false
            }
        ];
    }

    function test_keysScrollWithoutRoom(data: var) {
        const at = narrow();
        needKeys();
        const first = itemAt(at.scene, 0);
        mouseClick(first);
        tryCompare(at.scene.file, "opened", true);
        mouseMove(at.second, 10, 10);
        mouseMove(at.second, 12, 10);
        tryCompare(at.scene.view, "opened", true);
        if (!data.open) {
            mouseClick(at.second, 12, 10);
            tryCompare(at.scene.view, "visible", false);
        }
        keyClick(Qt.Key_Left);
        tryCompare(first, "highlighted", true);
        at.row.contentX = at.start;
        keyClick(Qt.Key_Right);
        tryCompare(at.second, "highlighted", true);
        tryCompare(at.scene.view, "visible", data.open);
        fuzzyCompare(at.right(), at.end, 0.01);
    }
}
