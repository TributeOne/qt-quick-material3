// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Templates as T
import QtTest
import Material3

// The style's PopupMenuButton against the measure files of the original
// (tools/golden/reference/popup_menu/menu.enabled.*.json, menu.open.*.json,
// divider.open.*.json), its icon and color, where it opens its menu, its signals and a
// second click while the menu is open.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. The state is watched from the start of each test; a
    // test that presses calls skipIfActivationLost() after it, before what it asserts
    // about it. Offscreen the application stays active.
    property bool activationLost: false

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    // The scene of the reference (tools/golden/lib/scenes/popup_menu.dart): the button at
    // 16, 16 with three entries, the third disabled; with divider, a separator before the
    // third. A second button at the right edge of the window.
    component TestScene: Item {
        id: sceneRoot

        property int platform: Theme.MacOS
        property int brightness: Theme.Light
        property bool divider: false
        readonly property Item root: sceneRoot.Window.contentItem

        property alias button: menuButton
        property alias rightButton: rightMenuButton
        property alias emptyButton: noEntries
        property alias first: item0
        property alias second: item1
        property alias third: item2
        property alias separator: menuSeparator

        property int triggered: 0
        property int opened: 0
        property int canceled: 0

        anchors.fill: parent
        Theme.platform: sceneRoot.platform
        Theme.brightness: sceneRoot.brightness
        Theme.fontFamily: roboto.name

        Rectangle {
            anchors.fill: parent
            color: sceneRoot.Theme.colorScheme.surface
        }

        PopupMenuButton {
            id: menuButton

            x: 16
            y: 16
            // The menu takes its theme from its parent item, the button
            // (docs/decisions/0017): it has the scene's
            onMenuOpened: ++sceneRoot.opened
            onMenuCanceled: ++sceneRoot.canceled

            MenuItem {
                id: item0

                text: "Item 1"
                onTriggered: ++sceneRoot.triggered
            }

            MenuItem {
                id: item1

                text: "Item 2"
                onTriggered: ++sceneRoot.triggered
            }

            MenuSeparator {
                id: menuSeparator

                visible: sceneRoot.divider
                height: sceneRoot.divider ? implicitHeight : 0
            }

            MenuItem {
                id: item2

                text: "Item 3"
                enabled: false
            }
        }

        PopupMenuButton {
            id: rightMenuButton

            x: 400 - 16 - width
            y: 16

            MenuItem {
                text: "Item 1"
            }
        }

        PopupMenuButton {
            id: noEntries

            x: 16
            y: 300
            onMenuOpened: ++sceneRoot.opened
        }
    }

    // A button whose menu is made when it opens for the first time, and one whose menu has
    // no entries then
    component LazyScene: Item {
        id: lazyRoot

        readonly property Item root: lazyRoot.Window.contentItem
        property alias button: lazyButton
        property alias emptyButton: lazyEmpty
        property int made: 0
        property list<string> log

        anchors.fill: parent
        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Dark
        Theme.fontFamily: roboto.name

        PopupMenuButton {
            id: lazyButton

            x: 16
            y: 16
            onMenuOpened: lazyRoot.log.push("opened")
            onMenuCanceled: lazyRoot.log.push("canceled")
            menuComponent: Menu {
                onAboutToShow: lazyRoot.log.push("about to show")

                MenuItem {
                    text: "Item 1"
                    onTriggered: lazyRoot.log.push("triggered")
                    Component.onCompleted: ++lazyRoot.made
                }

                MenuItem {
                    text: "Item 2"
                }
            }
        }

        PopupMenuButton {
            id: lazyEmpty

            x: 16
            y: 300
            onMenuOpened: lazyRoot.log.push("opened")
            menuComponent: Menu {}
        }
    }

    // A page with a button whose entries take the page away, in a Loader or in a StackView
    component LeavingScene: Item {
        id: leavingRoot

        readonly property Component page: pageComponent
        property alias loader: pageLoader
        property alias stack: pageStack
        property PopupMenuButton button: null
        property int operation: T.StackView.Immediate
        property int leaves: 0
        property bool gone: false

        function leave() {
            ++leavingRoot.leaves;
            pageLoader.active = false;
            if (pageStack.depth > 0)
                pageStack.replace(null, nextPage, leavingRoot.operation);
        }

        anchors.fill: parent
        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Light
        Theme.fontFamily: roboto.name

        Loader {
            id: pageLoader

            anchors.fill: parent
        }

        T.StackView {
            id: pageStack

            anchors.fill: parent
            // Without any transition a StackView keeps the pages it has replaced until it goes
            // itself (Qt 6.11.3: qquickstackview_p.cpp, viewItemTransitionFinished())
            replaceExit: Transition {
                NumberAnimation {
                    property: "opacity"
                    to: 0
                    duration: 100
                }
            }
        }

        Component {
            id: nextPage

            Item {}
        }

        Component {
            id: pageComponent

            Item {
                Component.onDestruction: leavingRoot.gone = true

                PopupMenuButton {
                    id: pageButton

                    x: 16
                    y: 16
                    Component.onCompleted: leavingRoot.button = pageButton

                    MenuItem {
                        text: "Item 1"
                        onTriggered: leavingRoot.leave()
                    }

                    MenuItem {
                        action: Action {
                            text: "Item 2"
                            onTriggered: leavingRoot.leave()
                        }
                    }
                }
            }
        }
    }

    component CountedButton: PopupMenuButton {
        property int entriesMade: 0
    }

    component OpeningScene: Item {
        property CountedButton button
        property int opened: 0

        Theme.brightness: Theme.Light
        Component.onCompleted: button.showButtonMenu()
    }

    function createScene(platform: int, brightness: int, divider: bool): TestScene {
        const scene = createTemporaryObject(sceneComponent, testCase, {
            platform: platform,
            brightness: brightness,
            divider: divider
        }) as TestScene;
        verify(scene);
        waitForRendering(scene);
        return scene;
    }

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
        mouseMove(testCase, 395, 395);
    }

    function sceneRect(item: Item): rect {
        return item.mapToItem(null, 0, 0, item.width, item.height);
    }

    function compareRect(actual: rect, x: real, y: real, width: real, height: real, what: string) {
        fuzzyCompare(actual.x, x, 0.001, what + " x");
        fuzzyCompare(actual.y, y, 0.001, what + " y");
        fuzzyCompare(actual.width, width, 0.001, what + " width");
        fuzzyCompare(actual.height, height, 0.001, what + " height");
    }

    function platforms(): var {
        return [
            {
                tag: "macos",
                platform: Theme.MacOS,
                box: 40,
                button: [16, 16, 40, 40]
            },
            {
                tag: "ios",
                platform: Theme.IOS,
                box: 48,
                button: [20, 20, 40, 40]
            }
        ];
    }

    function test_closedButtonAgainstTheReference_data(): var {
        return platforms();
    }

    // menu.enabled.macos.light.json and menu.enabled.ios.light.json: the part button
    function test_closedButtonAgainstTheReference(data: var) {
        const scene = createScene(data.platform, Theme.Light, false);
        compare(scene.button.width, data.box);
        compare(scene.button.height, data.box);
        compareRect(sceneRect(scene.button.background), data.button[0], data.button[1], data.button[2], data.button[3], "button");
        compare(scene.button.menu.visible, false);
        // the icon: 24 square in the middle of the container
        compare(scene.button.iconSize, 24);
        compareRect(sceneRect(scene.button.iconItem), data.button[0] + 8, data.button[1] + 8, 24, 24, "icon");
        // nobody sees the entries yet, so nothing of their look is made
        compare(scene.first.background, null);
        compare(scene.first.contentItem, null);
    }

    function test_openMenuAgainstTheReference_data(): var {
        return platforms();
    }

    // menu.open.*.light.json: over the button's whole box, the tap target included
    function test_openMenuAgainstTheReference(data: var) {
        const scene = createScene(data.platform, Theme.Light, false);
        scene.button.showButtonMenu();
        tryCompare(scene.button.menu, "opened", true);
        const menu = scene.button.menu;
        compare(menu.growsFromRight, false);
        compareRect(sceneRect(menu.background), 16, 16, 112, 160, "container");
        const entries = [scene.first, scene.second, scene.third];
        for (let i = 0; i < 3; ++i) {
            compareRect(sceneRect(entries[i]), 16, 24 + 48 * i, 112, 48, "item_" + i);
            const label = sceneRect(entries[i].labelItem);
            fuzzyCompare(label.x, 28, 0.001);
            fuzzyCompare(label.y, 38 + 48 * i, 0.001);
            fuzzyCompare(label.height, 20, 0.001);
        }
        // the button stays where it is, below the menu
        compareRect(sceneRect(scene.button.background), data.button[0], data.button[1], 40, 40, "button");
    }

    function test_dividerMenuAgainstTheReference_data(): var {
        return platforms();
    }

    // divider.open.*.light.json
    function test_dividerMenuAgainstTheReference(data: var) {
        const scene = createScene(data.platform, Theme.Light, true);
        scene.button.showButtonMenu();
        tryCompare(scene.button.menu, "opened", true);
        compareRect(sceneRect(scene.button.menu.background), 16, 16, 112, 176, "container");
        compareRect(sceneRect(scene.second), 16, 72, 112, 48, "item_1");
        compareRect(sceneRect(scene.separator.dividerItem), 16, 127.5, 112, 1, "divider");
        compareRect(sceneRect(scene.third), 16, 136, 112, 48, "item_2");
    }

    function test_iconAndColor_data(): var {
        return [
            {
                tag: "macos light",
                platform: Theme.MacOS,
                brightness: Theme.Light,
                icon: "more_horiz",
                color: "#dd000000"
            },
            {
                tag: "ios dark",
                platform: Theme.IOS,
                brightness: Theme.Dark,
                icon: "more_horiz",
                color: "#ffffffff"
            },
            {
                tag: "android light",
                platform: Theme.Android,
                brightness: Theme.Light,
                icon: "more_vert",
                color: "#dd000000"
            },
            {
                tag: "windows dark",
                platform: Theme.Windows,
                brightness: Theme.Dark,
                icon: "more_vert",
                color: "#ffffffff"
            }
        ];
    }

    // Icons.adaptive.more (icons.dart:20-31, 84) in the theme's icon color
    // (popup_menu.dart:1831; theme_data.dart:622-624; constants.dart:63, 69)
    function test_iconAndColor(data: var) {
        const scene = createScene(data.platform, data.brightness, false);
        compare(scene.button.icon.name, data.icon);
        verify(Qt.colorEqual(scene.button.color, data.color), "color " + scene.button.color);
        // an app's own icon and color
        scene.button.icon.name = "settings";
        compare(scene.button.icon.name, "settings");
        scene.button.color = "red";
        verify(Qt.colorEqual(scene.button.color, "red"));
    }

    function pointers(): var {
        return [
            {
                tag: "mouse",
                touch: false
            },
            {
                tag: "touch",
                touch: true
            }
        ];
    }

    function click(scene: TestScene, touch: bool, x: real, y: real) {
        clickOn(scene.root, touch, x, y);
    }

    function clickOn(root: Item, touch: bool, x: real, y: real) {
        if (touch) {
            touchEvent(root).press(0, root, x, y).commit();
            testCase.skipIfActivationLost();
            touchEvent(root).release(0, root, x, y).commit();
        } else {
            mousePress(root, x, y);
            testCase.skipIfActivationLost();
            mouseRelease(root, x, y);
        }
        testCase.skipIfActivationLost();
    }

    // A click opens the menu as showButtonMenu() does; menuCanceled() follows a close
    // without a triggered entry, triggered() of the entry a selection. Over its button the
    // open menu covers the button: a click there is one on the menu.
    function test_clickOpensTheMenu(data: var) {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.button.menu;
        click(scene, data.touch, 36, 36);
        compare(scene.opened, 1);
        compare(menu.visible, true);
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 16, 16, 112, 160, "container");
        compare(scene.canceled, 0);

        // the menu's padding above its first entry, where the button lies below: nothing
        click(scene, data.touch, 36, 20);
        compare(menu.opened, true);
        compare(scene.opened, 1);
        compare(scene.triggered, 0);

        // beside the menu
        click(scene, data.touch, 300, 300);
        compare(menu.opened, false);
        tryCompare(scene, "canceled", 1);
        tryCompare(menu, "visible", false);

        // an entry
        click(scene, data.touch, 36, 36);
        compare(scene.opened, 2);
        tryCompare(menu, "opened", true);
        click(scene, data.touch, 72, 96);
        compare(scene.triggered, 1);
        tryCompare(menu, "visible", false);
        compare(scene.canceled, 1);

        // the disabled entry does nothing; closing by other means is a cancel
        click(scene, data.touch, 36, 36);
        tryCompare(menu, "opened", true);
        click(scene, data.touch, 72, 144);
        compare(menu.opened, true);
        compare(scene.triggered, 1);
        menu.close();
        tryCompare(scene, "canceled", 2);
        tryCompare(menu, "visible", false);
    }

    function test_clickOpensTheMenu_data(): var {
        return pointers();
    }

    function test_secondClickCloses_data(): var {
        return pointers();
    }

    // A second click on the button while its menu is open closes the menu and does not
    // open it again: the menu's barrier takes the press. Under its button the menu leaves
    // the button's upper part free (16 to 48 on macOS).
    function test_secondClickCloses(data: var) {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.button.menu;
        scene.button.position = PopupMenuButton.Under;
        click(scene, data.touch, 36, 30);
        compare(scene.opened, 1);
        tryCompare(menu, "opened", true);
        compare(sceneRect(menu.background).y, 48);

        click(scene, data.touch, 36, 30);
        compare(menu.opened, false);
        tryCompare(scene, "canceled", 1);
        tryCompare(menu, "visible", false);
        wait(50);
        compare(menu.visible, false);
        compare(scene.opened, 1);
        compare(scene.triggered, 0);

        // and a third click opens it again
        click(scene, data.touch, 36, 30);
        compare(scene.opened, 2);
        tryCompare(menu, "opened", true);
    }

    function test_under_data(): var {
        return platforms();
    }

    // PopupMenuPosition.under: the box's bottom less half of the vertical padding, 8
    // (popup_menu.dart:1701-1706); offset moves the menu either way
    function test_under(data: var) {
        const scene = createScene(data.platform, Theme.Light, false);
        const button = scene.button;
        const menu = button.menu;
        compare(button.position, PopupMenuButton.Over);
        compare(button.offset, Qt.point(0, 0));
        button.position = PopupMenuButton.Under;
        button.showButtonMenu();
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 16, 16 + data.box - 8, 112, 160, "container");
        menu.close();
        tryCompare(menu, "visible", false);

        button.offset = Qt.point(10, 5);
        button.showButtonMenu();
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 26, 16 + data.box - 8 + 5, 112, 160, "container");
        menu.close();
        tryCompare(menu, "visible", false);

        button.position = PopupMenuButton.Over;
        button.showButtonMenu();
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 26, 21, 112, 160, "container");
    }

    function test_rightEdge_data(): var {
        return platforms();
    }

    // Nearer to the right edge of the window: the menu's right edge at the box's right
    // edge, and the surface grows from there (popup_menu.dart:875-877)
    function test_rightEdge(data: var) {
        const scene = createScene(data.platform, Theme.Light, false);
        const button = scene.rightButton;
        const menu = button.menu;
        compare(sceneRect(button).x + button.width, 400 - 16);
        button.showButtonMenu();
        compare(menu.growsFromRight, true);
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 400 - 16 - 112, 16, 112, 64, "container");
        // a wider entry while open: the right edges stay together
        (menu.itemAt(0) as MenuItem).text = "An entry that is wider than the narrowest menu";
        tryVerify(() => menu.width > 112);
        fuzzyCompare(sceneRect(menu.background).x + menu.background.width, 400 - 16, 0.001);

        // too near to the left edge for its offset: 8 from it (popup_menu.dart:908-925)
        menu.close();
        tryCompare(menu, "visible", false);
        button.offset = Qt.point(-400, 0);
        button.showButtonMenu();
        tryCompare(menu, "opened", true);
        compare(sceneRect(menu.background).x, 8);
    }

    // At equal distances from both edges the reading direction decides
    // (popup_menu.dart:881-886)
    function test_middleFollowsTheReadingDirection() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const button = scene.button;
        button.x = (400 - button.width) / 2;
        button.showButtonMenu();
        compare(button.menu.growsFromRight, false);
        tryCompare(button.menu, "opened", true);
        compare(sceneRect(button.menu.background).x, button.x);
        button.menu.close();
        tryCompare(button.menu, "visible", false);

        button.LayoutMirroring.enabled = true;
        compare(button.mirrored, true);
        button.showButtonMenu();
        compare(button.menu.growsFromRight, true);
        tryCompare(button.menu, "opened", true);
        fuzzyCompare(sceneRect(button.menu.background).x + 112, button.x + button.width, 0.001);
    }

    // Without entries nothing opens (popup_menu.dart:1731-1732)
    function test_noEntries() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        compare(scene.emptyButton.menu.count, 0);
        click(scene, false, 36, 320);
        wait(50);
        compare(scene.emptyButton.menu.visible, false);
        compare(scene.opened, 0);
    }

    // showButtonMenu() gives the menu no entry: a current entry does not move the menu,
    // which popup() with an item would do (Qt's template), and none is current after it
    function test_currentEntryDoesNotMoveTheMenu() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.button.menu;
        menu.currentIndex = 1;
        compare(menu.currentIndex, 1);
        scene.button.showButtonMenu();
        compare(menu.currentIndex, -1);
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 16, 16, 112, 160, "container");
        menu.close();
        tryCompare(menu, "visible", false);

        // the current entry of the last opening, reached by hover
        scene.button.showButtonMenu();
        tryCompare(menu, "opened", true);
        mouseMove(scene.root, 71, 96);
        mouseMove(scene.root, 72, 96);
        tryCompare(menu, "currentIndex", 1);
        menu.close();
        tryCompare(menu, "visible", false);
        mouseMove(scene.root, 395, 395);
        scene.button.showButtonMenu();
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 16, 16, 112, 160, "container");
    }

    // showButtonMenu() while the menu is open changes nothing
    function test_showWhileOpen() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        scene.button.showButtonMenu();
        tryCompare(scene.button.menu, "opened", true);
        scene.button.showButtonMenu();
        compare(scene.opened, 1);
        compare(scene.button.menu.opened, true);
    }

    // A click on the button while its menu closes opens the menu again, from its beginning:
    // after close(), after a triggered entry, and while the opening was not over yet. What
    // came of the opening before is told first.
    function test_opensAgainWhileItCloses_data(): var {
        const rows = [];
        for (const how of ["close", "entry", "half open"]) {
            for (const pointer of pointers())
                rows.push({
                    tag: how + ", " + pointer.tag,
                    how: how,
                    touch: pointer.touch
                });
        }
        return rows;
    }

    function test_opensAgainWhileItCloses(data: var) {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.button.menu;
        const order = [];
        scene.button.menuOpened.connect(() => order.push("opened"));
        scene.button.menuCanceled.connect(() => order.push("canceled"));
        scene.first.triggered.connect(() => order.push("triggered"));
        scene.button.showButtonMenu();
        if (data.how === "half open")
            tryVerify(() => menu.openProgress > 0.5);
        else
            tryCompare(menu, "opened", true);
        if (data.how === "entry")
            scene.first.click();
        else
            menu.close();
        compare(menu.closing, true);
        wait(30);
        compare(menu.visible, true);
        compare(menu.closing, true);

        click(scene, data.touch, 36, 36);
        const result = data.how === "entry" ? "triggered" : "canceled";
        compare(order, ["opened", result, "opened"]);
        compare(menu.closing, false);
        compare(menu.modal, true);
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 16, 16, 112, 160, "container");
        compare(menu.opacity, 1);
        compare(menu.parent, scene.button);
        compare(menu.count, 4);

        // it is as after any opening: an entry is triggered, a click beside it cancels
        click(scene, data.touch, 72, 96);
        tryCompare(menu, "visible", false);
        compare(scene.triggered, data.how === "entry" ? 2 : 1);
        compare(order, ["opened", result, "opened"]);
        click(scene, data.touch, 36, 36);
        tryCompare(menu, "opened", true);
        click(scene, data.touch, 300, 300);
        tryCompare(menu, "visible", false);
        compare(order, ["opened", result, "opened", "opened", "canceled"]);
    }

    // Closed and opened again within one handler
    function test_opensAgainAtOnce() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.button.menu;
        scene.button.showButtonMenu();
        tryCompare(menu, "opened", true);
        menu.close();
        scene.button.showButtonMenu();
        compare(scene.canceled, 1);
        compare(scene.opened, 2);
        tryCompare(menu, "opened", true);
        wait(50);
        compare(scene.canceled, 1);
        scene.first.click();
        tryCompare(menu, "visible", false);
        compare(scene.triggered, 1);
        compare(scene.canceled, 1);
    }

    // At the right edge the menu opened again has its place there
    function test_opensAgainAtTheRightEdge() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.rightButton.menu;
        scene.rightButton.showButtonMenu();
        tryCompare(menu, "opened", true);
        const before = sceneRect(menu.background);
        menu.close();
        wait(30);
        scene.rightButton.showButtonMenu();
        compare(menu.closing, false);
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), before.x, before.y, before.width, before.height, "container");
    }

    // The focus goes back to the button once the menu that was opened again has closed
    function test_focusAfterOpeningAgain() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.button.menu;
        // A menu that a test before this one left open and that went with its scene leaves its
        // focus in Qt's overlay (Qt 6.11.3, found by test); one that closes clears it
        scene.button.showButtonMenu();
        tryCompare(menu, "opened", true);
        menu.close();
        tryCompare(menu, "visible", false);
        scene.button.forceActiveFocus(Qt.TabFocusReason);
        tryCompare(scene.button, "activeFocus", true);
        scene.button.showButtonMenu();
        tryCompare(menu, "opened", true);
        compare(scene.button.activeFocus, false);
        menu.close();
        wait(30);
        scene.button.showButtonMenu();
        tryCompare(menu, "opened", true);
        keyClick(Qt.Key_Down);
        compare(menu.currentIndex, 0);
        keyClick(Qt.Key_Escape);
        tryCompare(menu, "visible", false);
        tryCompare(scene.button, "activeFocus", true);
    }

    // A menuComponent: no menu and no entry before the first opening, then the whole menu
    // in the turn of the click, the same one every time. An opening reads what it wants anew.
    function test_menuComponent_data(): var {
        return pointers();
    }

    function test_menuComponent(data: var) {
        const scene = createTemporaryObject(lazyComponent, testCase) as LazyScene;
        verify(scene);
        waitForRendering(scene);
        const button = scene.button;
        compare(button.menu, null);
        compare(scene.made, 0);

        clickOn(scene.root, data.touch, 36, 36);
        const menu = button.menu;
        verify(menu);
        compare(scene.made, 1);
        compare(menu.count, 2);
        compare(scene.log, ["opened", "about to show"]);
        compare(Qt.colorEqual(menu.background.Theme.colorScheme.surface, button.Theme.colorScheme.surface), true);
        tryCompare(menu, "opened", true);
        compareRect(sceneRect(menu.background), 16, 16, 112, 112, "container");
        clickOn(scene.root, data.touch, 72, 48);
        tryCompare(menu, "visible", false);
        compare(scene.log, ["opened", "about to show", "triggered"]);

        button.showButtonMenu();
        compare(button.menu, menu);
        compare(scene.made, 1);
        tryCompare(menu, "opened", true);
        menu.close();
        wait(30);
        button.showButtonMenu();
        compare(scene.made, 1);
        tryCompare(menu, "opened", true);
        menu.close();
        tryCompare(menu, "visible", false);
        compare(scene.log.slice(3), ["opened", "about to show", "canceled", "opened", "about to show", "canceled"]);
    }

    // The item around the button opens the menu when it is complete, before the button is
    function test_openedByAnItemThatIsJustMade_data(): var {
        return [
            {
                tag: "entries",
                component: openingComponent
            },
            {
                tag: "menuComponent",
                component: lazyOpeningComponent
            }
        ];
    }

    function test_openedByAnItemThatIsJustMade(data: var) {
        const scene = createTemporaryObject(data.component, testCase.Window.contentItem) as OpeningScene;
        verify(scene);
        tryVerify(() => scene.button.menu?.opened ?? false);
        compare(scene.button.menu.count, 1);
        compare(scene.opened, 1);
        compare(scene.button.entriesMade, 1);
        scene.button.menu.close();
        tryCompare(scene.button.menu, "visible", false);
    }

    // Whether there are entries is asked once they are made (popup_menu.dart:1730-1732)
    function test_menuComponentWithoutEntries() {
        const scene = createTemporaryObject(lazyComponent, testCase) as LazyScene;
        verify(scene);
        waitForRendering(scene);
        scene.emptyButton.showButtonMenu();
        verify(scene.emptyButton.menu);
        compare(scene.emptyButton.menu.visible, false);
        compare(scene.log, []);
    }

    function test_thePageGoesWithTheMenu_data(): var {
        return [
            {
                tag: "loader",
                stack: false,
                entry: 0
            },
            {
                tag: "loader, by an action",
                stack: false,
                entry: 1
            },
            {
                tag: "loader, closed before",
                stack: false,
                entry: -1
            },
            {
                tag: "stack view, at once",
                stack: true,
                operation: T.StackView.Immediate,
                entry: 0
            },
            {
                tag: "stack view, with a transition",
                stack: true,
                operation: T.StackView.ReplaceTransition,
                entry: 0
            }
        ];
    }

    // An entry that changes the page takes the button away while its menu closes. A Loader ends the
    // functions of what it lets go at once; a StackView deletes the page later and as a whole.
    function test_thePageGoesWithTheMenu(data: var) {
        failOnWarning(/Error|Internal error|not a function/);
        const scene = createTemporaryObject(leavingComponent, testCase) as LeavingScene;
        verify(scene);
        if (data.stack) {
            scene.operation = data.operation;
            scene.stack.push(scene.page, T.StackView.Immediate);
        } else {
            scene.loader.sourceComponent = scene.page;
        }
        verify(scene.button);
        waitForRendering(scene);
        const menu = scene.button.menu;
        scene.button.showButtonMenu();
        tryCompare(menu, "opened", true);
        if (data.entry < 0) {
            menu.close();
            scene.leave();
        } else {
            const box = sceneRect(menu.itemAt(data.entry));
            clickOn(testCase.Window.contentItem, false, box.x + box.width / 2, box.y + box.height / 2);
        }
        compare(scene.leaves, 1);
        tryCompare(scene, "gone", true);
        wait(50);
        compare(scene.leaves, 1);
    }

    // The entries are the menu's, in their order; a disabled button opens nothing
    function test_entriesAndDisabled() {
        const scene = createScene(Theme.MacOS, Theme.Light, false);
        const menu = scene.button.menu;
        compare(menu.count, 4);
        compare(menu.itemAt(0), scene.first);
        compare(menu.itemAt(3), scene.third);
        scene.button.enabled = false;
        click(scene, false, 36, 36);
        wait(50);
        compare(menu.visible, false);
        compare(scene.opened, 0);
    }

    name: "PopupMenuButton"
    when: windowShown
    width: 400
    height: 400
    visible: true

    FontLoader {
        id: roboto

        // the font of the reference pictures; labelLarge is its Medium
        source: "../../../tools/golden/fonts/Roboto-Medium.ttf"
    }

    Component {
        id: openingComponent

        OpeningScene {
            id: openingScene

            button: CountedButton {
                id: counted

                parent: openingScene
                onMenuOpened: ++openingScene.opened

                MenuItem {
                    text: "Item 1"
                    Component.onCompleted: ++counted.entriesMade
                }
            }
        }
    }

    Component {
        id: lazyOpeningComponent

        OpeningScene {
            id: lazyOpeningScene

            button: CountedButton {
                id: lazyCounted

                parent: lazyOpeningScene
                onMenuOpened: ++lazyOpeningScene.opened
                menuComponent: Menu {
                    MenuItem {
                        text: "Item 1"
                        Component.onCompleted: ++lazyCounted.entriesMade
                    }
                }
            }
        }
    }

    Component {
        id: leavingComponent

        LeavingScene {}
    }

    Component {
        id: lazyComponent

        LazyScene {}
    }

    Component {
        id: sceneComponent

        TestScene {}
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
