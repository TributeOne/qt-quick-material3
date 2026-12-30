// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// What scrolls a menu that is higher than its room: a finger and the wheel of a mouse, and not a
// mouse that is moved with its button down, which the source's scrollables do not listen to
// (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120). A touchpad is in
// tst_menuscroll.cpp. An entry that becomes the current one is brought into view, but not by a
// mouse that comes to it.
TestCase {
    id: testCase

    property int chosen: 0

    Component {
        id: longMenu

        Menu {
            Theme.platform: Theme.IOS

            Repeater {
                model: 12

                MenuItem {
                    required property int index

                    text: "Entry " + index
                    onTriggered: ++testCase.chosen
                }
            }
        }
    }

    component Entry: MenuItem {
        required property int index

        text: "Entry " + index
    }

    // A long menu, a long submenu and the long menu of a bar
    Component {
        id: longMenus

        Item {
            property alias menu: plainMenu
            property alias outer: outerMenu
            property alias sub: subMenu
            property alias bar: menuBar
            property alias ofBar: barMenu

            anchors.fill: parent

            Menu {
                id: plainMenu

                Repeater {
                    model: 12

                    Entry {}
                }
            }

            Menu {
                id: outerMenu

                Menu {
                    id: subMenu

                    title: "More"

                    Repeater {
                        model: 12

                        Entry {}
                    }
                }
            }

            MenuBar {
                id: menuBar

                Menu {
                    id: barMenu

                    title: "File"

                    Repeater {
                        model: 12

                        Entry {}
                    }
                }
            }
        }
    }

    name: "MenuMouse"
    when: windowShown
    width: 400
    height: 300
    visible: true

    // No menu opens below a mouse that an earlier test has left there
    function init() {
        failOnWarning(/TypeError|ReferenceError|[Bb]inding loop/);
        mouseMove(testCase, 395, 295);
    }

    function test_whatScrollsIt() {
        const menu = createTemporaryObject(longMenu, testCase) as Menu;
        menu.popup(testCase, 16, 16);
        tryCompare(menu, "opened", true);
        const list = menu.contentItem as ListView;
        verify(list.contentHeight > list.height + 100);
        const start = list.contentY;

        mousePress(testCase, 60, 220);
        for (let y = 210; y >= 80; y -= 10)
            mouseMove(testCase, 60, y, 8);
        compare(list.contentY, start);
        // the press ends on another entry than it began on: neither is chosen, and the menu stays
        mouseRelease(testCase, 60, 80);
        wait(50);
        compare(list.contentY, start);
        compare(testCase.chosen, 0);
        compare(menu.opened, true);

        mouseWheel(testCase, 60, 80, 0, -120);
        tryVerify(() => list.contentY > start);
        compare(menu.opened, true);
        list.cancelFlick();
        list.contentY = start;

        const touch = touchEvent(testCase);
        touch.press(0, testCase, 60, 220).commit();
        for (let y = 210; y >= 80; y -= 10) {
            wait(8);
            touch.move(0, testCase, 60, y).commit();
        }
        tryVerify(() => list.contentY > start + 50);
        touch.release(0, testCase, 60, 80).commit();
        compare(testCase.chosen, 0);
        compare(menu.opened, true);
        list.cancelFlick();
        list.contentY = start;

        // a click still chooses
        tryCompare(list, "moving", false);
        mouseClick(testCase, 60, 80);
        tryCompare(menu, "visible", false);
        compare(testCase.chosen, 1);
    }

    // One entry below the last whole one is cut at the lower edge, 14 of it are seen
    function cutAt(menu: Menu): int {
        const list = menu.contentItem as ListView;
        const index = Math.floor(list.height / menu.itemAt(0).height) + 1;
        list.contentY = menu.itemAt(index).y + 14 - list.height;
        return index;
    }

    // Opens one of the menus of longMenus and gives it back
    function openLong(tag: string): Menu {
        const page = createTemporaryObject(longMenus, testCase);
        verify(page);
        if (tag === "a menu") {
            page.menu.popup(testCase, 16, 16);
        } else if (tag === "a submenu") {
            page.outer.popup(testCase, 16, 16);
            tryCompare(page.outer, "opened", true);
            page.outer.currentIndex = 0;
        } else {
            if (Qt.platform.pluginName === "cocoa")
                skip("Qt shows this menu bar in the bar of the system");
            waitForRendering(page);
            page.bar.itemAt(0).triggered();
        }
        const menu = tag === "a menu" ? page.menu : tag === "a submenu" ? page.sub : page.ofBar;
        tryCompare(menu, "opened", true);
        waitForRendering(testCase);
        verify(menu.contentItem.contentHeight > menu.contentItem.height + 100);
        return menu;
    }

    function menus(): var {
        return [
            {
                tag: "a menu"
            },
            {
                tag: "a submenu"
            },
            {
                tag: "the menu of a bar"
            }
        ];
    }

    // A mouse that comes to an entry that is cut makes it the current one and scrolls nothing. The
    // sources: in a menu of an anchor or a bar a hover asks for the focus
    // (menu_anchor.dart:1359-1372, 2266-2286), which scrolls nothing by itself (flutter 3.41.7:
    // widgets/focus_manager.dart:1153-1191; only a step by a key does,
    // widgets/focus_traversal.dart:205-220); the entries of a popup menu do not even take the
    // focus (popup_menu.dart:463-475, ink_well.dart:1459-1462).
    function test_pointingScrollsNothing_data(): var {
        return menus();
    }

    function test_pointingScrollsNothing(data: var) {
        const menu = openLong(data.tag);
        const list = menu.contentItem as ListView;
        const edge = list.mapToItem(testCase, 60, list.height - 4);
        const index = cutAt(menu);
        const start = list.contentY;
        mouseMove(testCase, edge.x, edge.y - 1);
        mouseMove(testCase, edge.x, edge.y);
        tryCompare(menu, "currentIndex", index);
        waitForRendering(list, 100);
        compare(list.contentY, start);
    }

    // An entry that is cut and that a mouse lies on, the current one
    function pointed(tag: string): var {
        const menu = openLong(tag);
        const list = menu.contentItem as ListView;
        const edge = list.mapToItem(testCase, 60, list.height - 4);
        const index = cutAt(menu);
        mouseMove(testCase, edge.x, edge.y - 1);
        mouseMove(testCase, edge.x, edge.y);
        tryCompare(menu, "currentIndex", index);
        cutAt(menu);
        const entry = menu.itemAt(index);
        return {
            menu: menu,
            index: index,
            bottom: () => entry.y + entry.height - list.contentY - list.height
        };
    }

    // What an app makes the current one is brought into view, also the entry a mouse lies on
    function test_currentIndexScrolls_data(): var {
        return menus();
    }

    function test_currentIndexScrolls(data: var) {
        const at = pointed(data.tag);
        at.menu.currentIndex = -1;
        verify(at.bottom() > 10);
        at.menu.currentIndex = at.index;
        fuzzyCompare(at.bottom(), 0, 0.01);
    }

    // A step by a key too (flutter 3.41.7: widgets/focus_traversal.dart:205-220)
    function test_keysScroll_data(): var {
        return menus();
    }

    function test_keysScroll(data: var) {
        const at = pointed(data.tag);
        at.menu.currentIndex = at.index - 1;
        verify(at.bottom() > 10);
        keyClick(Qt.Key_Down);
        compare(at.menu.currentIndex, at.index);
        fuzzyCompare(at.bottom(), 0, 0.01);
    }
}
