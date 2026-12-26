// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// Where the menu of a PopupMenuButton opens under Theme.Material3Expressive: from the
// button's box as with Theme.Material3 (popup_menu.dart:1697-1714), and that box is the
// button's render box, the tap target, which the Expressive defaults of an IconButton pad to
// 48 on every platform (generated/icon_button_defaults_m3e.g.dart:270). So where the theme
// does not pad tap targets, on the desktop, the box is 48 by 48 where it is 40 by 40 with
// Material 3: a menu that opens under its button is 8 lower in a button that stands at the
// same place, and one that opens over it starts at the box's corner, which lies 4 outside the
// container. Where the theme pads tap targets nothing changes.
//
// What Material 3 is: tst_popupmenubutton.qml.
TestCase {
    id: testCase

    component Stage: Item {
        property alias button: menuButton

        width: 400
        height: 400
        Theme.brightness: Theme.Light

        PopupMenuButton {
            id: menuButton

            x: 16
            y: 16

            MenuItem {
                text: "Item 1"
            }

            MenuItem {
                text: "Item 2"
            }
        }
    }

    function sceneRect(item: Item): rect {
        return item.mapToItem(null, 0, 0, item.width, item.height);
    }

    // Where the menu's container is once it is open, then closed again
    function placeOfTheMenu(stage: Stage): point {
        stage.button.showButtonMenu();
        tryCompare(stage.button.menu, "opened", true);
        const box = testCase.sceneRect(stage.button.menu.background);
        stage.button.menu.close();
        tryCompare(stage.button.menu, "visible", false);
        return Qt.point(box.x, box.y);
    }

    function test_place_data(): list<var> {
        return [
            {
                "tag": "macos",
                "platform": Theme.MacOS,
                "box": 40
            },
            {
                "tag": "android",
                "platform": Theme.Android,
                "box": 48
            }
        ];
    }

    function test_place(data) {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = data.platform;
        const button = stage.button;
        const container = button.background as ButtonContainer;

        for (const expressive of [false, true, false]) {
            stage.Theme.styleVariant = expressive ? Theme.Material3Expressive : Theme.Material3;
            const what = expressive ? "Expressive" : "Material 3";
            const box = expressive ? 48 : data.box;
            compare(button.width, box, what);
            compare(button.height, box, what);
            compare(container.width, 40, what);
            compare(testCase.sceneRect(container).y, 16 + (box - 40) / 2, what);

            // over: at the corner of the box, which is the button's
            button.position = PopupMenuButton.Over;
            compare(placeOfTheMenu(stage), Qt.point(16, 16), what + ", over");
            // under: the box's bottom less half of the vertical padding, 8
            button.position = PopupMenuButton.Under;
            compare(placeOfTheMenu(stage), Qt.point(16, 16 + box - 8), what + ", under");
        }
    }

    name: "PopupMenuButtonExpressive"
    when: windowShown
    width: 420
    height: 420

    Component {
        id: stageComponent

        Stage {}
    }
}
