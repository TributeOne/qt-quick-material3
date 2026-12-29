// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import Material3

// What scrolls a menu that is higher than its room: a finger and the wheel of a mouse, and not a
// mouse that is moved with its button down, which the source's scrollables do not listen to
// (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120). A touchpad is in
// tst_menuscroll.cpp.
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

    name: "MenuMouse"
    when: windowShown
    width: 400
    height: 300
    visible: true

    function test_whatScrollsIt() {
        failOnWarning(/TypeError|ReferenceError|[Bb]inding loop/);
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
}
