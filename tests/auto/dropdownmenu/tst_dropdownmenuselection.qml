// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// A DropdownMenu that is a button, with Theme.StyleControls: no gesture selects its text, shows a
// handle or the toolbar, or gives a field the focus that takes none (dropdown_menu.dart:1311-1314,
// 1377-1379: enableInteractiveSelection; widgets/text_selection.dart:2462, 2749, 2896, 2954).
TestCase {
    id: testCase

    property bool activationLost: false

    component Stage: Item {
        id: stage

        property int platform: Theme.IOS
        readonly property alias menu: menu

        width: 600
        height: 600
        Theme.platform: stage.platform
        Theme.selectionControls: Theme.StyleControls

        DropdownMenu {
            id: menu

            x: 40
            y: 100
            // one word, so that a press anywhere in it is in the word
            initialSelection: 1

            DropdownMenuEntry {
                value: 1
                label: "Alphabetagammadelta"
            }

            DropdownMenuEntry {
                value: 2
                label: "Two"
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    name: "DropdownMenuSelection"
    when: windowShown
    width: 600
    height: 600
    visible: true

    function init() {
        // a tap of the test before is no first tap of a double one
        wait(Application.styleHints.mouseDoubleClickInterval + 50);
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function tap(item: Item, held: int) {
        const touch = touchEvent(item);
        touch.press(0, item, 40, 24).commit();
        wait(held);
        touch.release(0, item, 40, 24).commit();
        wait(0);
    }

    function test_noSelection_data(): var {
        const rows = [];
        for (const [name, platform, selectOnly] of [["android", Theme.Android, false], ["ios", Theme.IOS, false], ["macos, select only", Theme.MacOS, true]]) {
            for (const gesture of ["long press", "double tap", "secondary click"])
                rows.push({
                    tag: `${name}, ${gesture}`,
                    platform: platform,
                    selectOnly: selectOnly,
                    gesture: gesture
                });
        }
        return rows;
    }

    function test_noSelection(data: var) {
        const stage = createTemporaryObject(stageComponent, testCase, {
            platform: data.platform
        }) as Stage;
        verify(stage);
        const menu = stage.menu;
        const field = menu.fieldItem;
        menu.selectOnly = data.selectOnly;
        waitForRendering(stage);
        if (data.gesture === "long press") {
            tap(field, 700);
        } else if (data.gesture === "double tap") {
            tap(field, 0);
            wait(50);
            tap(field, 0);
        } else {
            mouseClick(field, 40, 24, Qt.RightButton);
            wait(0);
        }
        if (testCase.activationLost)
            skip("The application was not the active one; rerun.");
        compare(field.selectedText, "");
        compare(field.selectionHandles.startHandleItem, null);
        compare(field.selectionHandles.endHandleItem, null);
        compare(field.selectionHandles.toolbarShowing, false);
        if (!data.selectOnly)
            compare(field.activeFocus, false);
        if (data.gesture !== "double tap")
            compare(menu.isOpen, false);
        menu.close();
        tryCompare(menu.menu, "visible", false);
    }
}
