// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtTest
import Material3

// DropdownMenu (dropdown_menu.dart and its test, dropdown_menu_test.dart): its size and that of its
// menu, what opens and closes it, what is highlighted and filtered, the keys, what a choice does, and
// where the focus is: in a plain page, in one with a scope of its own and in a StackView. The rules
// as plain functions are in tst_dropdownmenuparts.qml, what assistive technology is told in
// tst_dropdownmenuaccessible.cpp.
TestCase {
    id: testCase

    property bool activationLost: false

    component Stage: Item {
        id: stage

        property int platform: Theme.MacOS
        property int variant: Theme.Material3
        property var chosen: []
        // The keys that nothing took
        property var passed: []
        readonly property alias menu: menu
        readonly property alias other: other

        width: 600
        height: 600
        Theme.fontFamily: "Roboto"
        Theme.brightness: Theme.Light
        Theme.platform: stage.platform
        Theme.styleVariant: stage.variant
        Keys.onPressed: event => stage.passed.push(event.key)

        TextField {
            id: other

            x: 40
            y: 10
            width: 200
        }

        DropdownMenu {
            id: menu

            x: 40
            y: 100
            onSelected: value => stage.chosen.push(value)

            DropdownMenuEntry {
                value: 0
                label: "Item 0"
            }

            DropdownMenuEntry {
                value: 1
                label: "Menu 1"
            }

            DropdownMenuEntry {
                value: 2
                label: "Item 2"
                enabled: false
            }

            DropdownMenuEntry {
                value: 3
                label: "Item 3"
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: entryComponent

        DropdownMenuEntry {}
    }

    // A DropdownMenu that has its entries when it is made
    Component {
        id: bareComponent

        DropdownMenu {
            x: 40
            y: 100
        }
    }

    // A page that opens the menu as soon as it is there, before the DropdownMenu is complete
    Component {
        id: openedComponent

        Item {
            readonly property alias menu: opened

            Component.onCompleted: opened.open()

            DropdownMenu {
                id: opened

                initialSelection: 2

                DropdownMenuEntry {
                    value: 1
                    label: "One"
                }

                DropdownMenuEntry {
                    value: 2
                    label: "Two"
                }
            }
        }
    }

    component MenuInALayout: ColumnLayout {
        readonly property alias menu: inLayout

        DropdownMenu {
            id: inLayout
        }
    }

    Component {
        id: layoutComponent

        MenuInALayout {}
    }

    Component {
        id: scopeComponent

        FocusScope {
            anchors.fill: parent
        }
    }

    Component {
        id: stackComponent

        StackView {
            anchors.fill: parent
            initialItem: Item {}
        }
    }

    Component {
        id: spyComponent

        SignalSpy {}
    }

    Connections {
        function onActiveChanged() {
            if (!testCase.Window.active)
                testCase.activationLost = true;
        }

        target: testCase.Window.window
    }

    name: "DropdownMenu"
    when: windowShown
    width: 600
    height: 600
    visible: true

    property Stage lastStage: null

    function init() {
        testCase.activationLost = false;
        failOnWarning(/TypeError|ReferenceError|[Bb]inding loop/);
        mouseMove(testCase, 590, 590);
    }

    // see tst_menuanchor.qml
    function cleanup() {
        const menu = testCase.lastStage?.menu ?? null;
        if (menu === null)
            return;
        menu.close();
        tryCompare(menu.menu, "visible", false);
    }

    function needKeys() {
        const window = testCase.Window.window;
        if (!window.active && Qt.platform.pluginName === "offscreen") {
            window.requestActivate();
            tryCompare(window, "active", true);
        }
        if (!window.active)
            skip("A real window that is not the active one of the desktop: no keys reach it");
        testCase.activationLost = false;
    }

    function createStage(properties: var): Stage {
        const stage = createTemporaryObject(stageComponent, testCase, properties ?? {}) as Stage;
        verify(stage);
        testCase.lastStage = stage;
        waitForRendering(stage);
        return stage;
    }

    function entry(properties: var): DropdownMenuEntry {
        return createTemporaryObject(entryComponent, testCase, properties) as DropdownMenuEntry;
    }

    // so many entries, "Entry a." and on
    function many(count: int): var {
        const entries = [];
        for (let i = 0; i < count; ++i)
            entries.push(entry({
                value: i,
                label: `Entry ${String.fromCharCode(97 + i)}.`
            }));
        return entries;
    }

    // In the page of a stage, whose platform it has
    function createBare(stage: Stage, properties: var): DropdownMenu {
        stage.menu.visible = false;
        const menu = createTemporaryObject(bareComponent, stage, properties) as DropdownMenu;
        verify(menu);
        waitForRendering(stage);
        return menu;
    }

    function finger(item: Item, x: real, y: real, held: int) {
        const touch = touchEvent(item);
        touch.press(0, item, x, y).commit();
        wait(held);
        touch.release(0, item, x, y).commit();
    }

    function openSettled(menu: DropdownMenu) {
        menu.open();
        tryCompare(menu.menu, "opened", true);
        waitForRendering(testCase);
    }

    function type(text: string) {
        for (const letter of text)
            keyClick(letter);
    }

    function entryOf(menu: DropdownMenu, index: int): DropdownMenuItem {
        return menu.entryAt(index) as DropdownMenuItem;
    }

    // The index of the entry with the ground of the highlight, -1 without one
    function markedOf(menu: DropdownMenu): int {
        for (let i = 0; i < menu.menu.count; ++i) {
            if (entryOf(menu, i).markItem.visible)
                return i;
        }
        return -1;
    }

    function labelsOf(menu: DropdownMenu): var {
        const labels = [];
        for (let i = 0; i < menu.menu.count; ++i)
            labels.push(entryOf(menu, i).description.label);
        return labels;
    }

    function xOf(item: Item): real {
        return item.mapToItem(testCase, 0, 0).x;
    }

    function clickField(menu: DropdownMenu) {
        mouseClick(menu.fieldItem, 20, 28);
        // the next click is no second one of a double click
        wait(Application.styleHints.mouseDoubleClickInterval + 20);
    }

    function test_defaults() {
        const menu = createStage().menu;
        compare(menu.text, "");
        compare(menu.isOpen, false);
        compare(menu.enableFilter, false);
        compare(menu.enableSearch, true);
        compare(menu.selectOnly, false);
        compare(menu.showTrailingIcon, true);
        compare(menu.closeBehavior, DropdownMenu.All);
        compare(menu.border, TextField.Outline);
        compare(menu.buttonItem.icon.name, "arrow_drop_down");
        // nothing is made for a menu that was never open
        compare(menu.menu.count, 0);
    }

    // dropdown_menu_test.dart:763-823: the entry's padding of 28, the button's room and the 16 of a
    // field without an icon, 40 with one
    function test_width_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                icon: "",
                more: 28 + 56 + 16
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                icon: "",
                more: 28 + 48 + 16
            },
            {
                tag: "ios with an icon",
                platform: Theme.IOS,
                icon: "search",
                more: 28 + 56 + 40
            },
            {
                tag: "macos with an icon",
                platform: Theme.MacOS,
                icon: "search",
                more: 28 + 48 + 40
            }
        ];
    }

    function test_width(data: var) {
        const stage = createStage({
            platform: data.platform
        });
        const menu = createBare(stage, {
            leadingIcon: data.icon,
            dropdownMenuEntries: [entry({
                    label: "An entry that is wider than the others"
                })]
        });
        openSettled(menu);
        const text = entryOf(menu, 0).labelItem.implicitWidth;
        fuzzyCompare(menu.width, text + data.more, 0.01);
        fuzzyCompare(menu.menu.width, menu.width, 0.01);
        fuzzyCompare(entryOf(menu, 0).width, menu.width, 0.01);
        menu.close();
    }

    function test_leastWidth() {
        compare(createBare(createStage(), {}).width, 112); // dropdown_menu.dart:63
    }

    // The entries are measured once, and outside the menu: with the density of the platform, 8 beside an
    // icon on a desktop, where the menu has 12 (dropdown_menu.dart:1232-1239, 1814)
    function test_widthOfTheFirstEntries() {
        const menu = createBare(createStage(), {
            showTrailingIcon: false,
            dropdownMenuEntries: [entry({
                    label: "An entry with an icon",
                    leadingIcon: "edit",
                    trailingIcon: "delete"
                })]
        });
        openSettled(menu);
        const text = entryOf(menu, 0).labelItem.implicitWidth;
        fuzzyCompare(menu.width, text + 28 + 2 * (24 + 8) + 16, 0.01);
        fuzzyCompare(entryOf(menu, 0).implicitWidth, text + 28 + 2 * (24 + 12), 0.01);
        const width = menu.width;
        menu.dropdownMenuEntries = [entry({
                label: "An entry that is much, much longer than the one that was there at first"
            })];
        compare(menu.width, width);
        // the menu grows beyond the field, and the label does not wrap
        verify(menu.menu.width > width);
        compare(entryOf(menu, 0).height, 48);
        menu.close();
    }

    function test_height_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 56
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 48
            }
        ];
    }

    function test_height(data: var) {
        const menu = createStage({
            platform: data.platform
        }).menu;
        compare(menu.height, data.height);
        const button = menu.buttonItem;
        compare(button.x + button.width + 4, menu.width);
        fuzzyCompare(button.y + button.height / 2, menu.height / 2, 0.01);
        menu.helperText = "Help";
        verify(menu.height > data.height);
        fuzzyCompare(button.y + button.height / 2, data.height / 2, 0.01);
    }

    // dropdown_menu_test.dart:705-761, 2980-3021
    function test_ownWidth() {
        const stage = createStage();
        const long = entryComponent.createObject(stage, {
            label: "A label that is much too long for a field that is so narrow"
        }) as DropdownMenuEntry;
        stage.menu.width = 160;
        stage.menu.dropdownMenuEntries = [long];
        openSettled(stage.menu);
        compare(stage.menu.menu.width, 160);
        verify(entryOf(stage.menu, 0).labelItem.width <= 160 - 28);
        verify(entryOf(stage.menu, 0).height > 48);
        stage.menu.width = 400;
        tryCompare(stage.menu.menu, "width", 400);
    }

    // A layout rounds the width up that the DropdownMenu asks for (Qt 6.11.3: qquicklayout.cpp,
    // effectiveSizeHints_helper()), which gives it none of its own
    function test_theWidthOfALayout() {
        const stage = createStage();
        stage.menu.visible = false;
        const layout = createTemporaryObject(layoutComponent, stage) as MenuInALayout;
        const menu = layout.menu;
        menu.labelText = "A label that is not as wide as whole pixels";
        waitForRendering(stage);
        verify(menu.width > menu.implicitWidth, `${menu.width}, ${menu.implicitWidth}`);
        menu.dropdownMenuEntries = [entry({
                label: "An entry that came later, and is much, much longer than all that was there"
            })];
        openSettled(menu);
        verify(menu.menu.width > menu.width);
        compare(entryOf(menu, 0).height, 48);
        menu.close();
        // more than a pixel more is a width that was given
        layout.width = Math.ceil(menu.implicitWidth) + 1;
        menu.Layout.fillWidth = true;
        tryCompare(menu, "width", layout.width);
        openSettled(menu);
        compare(menu.menu.width, menu.width);
        verify(entryOf(menu, 0).labelItem.width <= menu.width - 28);
        menu.close();
    }

    // dropdown_menu_test.dart:1100-1323
    function test_level_data(): var {
        const cases = [];
        for (const mirrored of [false, true]) {
            for (const icon of ["", "search"]) {
                for (const variant of [Theme.Material3, Theme.Material3Expressive]) {
                    for (const platform of [Theme.IOS, Theme.MacOS])
                        cases.push({
                            tag: `${mirrored ? "rtl" : "ltr"} ${icon} ${variant === Theme.Material3 ? "m3" : "expressive"} ${platform === Theme.IOS ? "ios" : "macos"}`,
                            mirrored: mirrored,
                            icon: icon,
                            variant: variant,
                            platform: platform
                        });
                }
            }
        }
        return cases;
    }

    function test_level(data: var) {
        const stage = createStage({
            platform: data.platform,
            variant: data.variant
        });
        const touch = data.platform === Theme.IOS;
        const menu = stage.menu;
        menu.LayoutMirroring.enabled = data.mirrored;
        menu.leadingIcon = data.icon;
        menu.width = 300;
        const withIcon = entryComponent.createObject(stage, {
            label: "With",
            leadingIcon: "search"
        }) as DropdownMenuEntry;
        const without = entryComponent.createObject(stage, {
            label: "Without"
        }) as DropdownMenuEntry;
        menu.dropdownMenuEntries = [without, withIcon];
        openSettled(menu);
        const start = item => data.mirrored ? 340 - xOf(item) - item.width : xOf(item) - 40;
        fuzzyCompare(start(entryOf(menu, 0).labelItem), data.icon === "" ? 16 : touch ? 52 : 44, 0.01);
        if (data.variant === Theme.Material3) {
            fuzzyCompare(start(entryOf(menu, 1).labelItem), 52, 0.01);
            fuzzyCompare(start(entryOf(menu, 1).iconItem), 12, 0.01);
        }
        if (data.icon !== "")
            fuzzyCompare(start(menu.fieldItem.prefixIconItem), touch ? 12 : 8, 0.01);
        // the button in its padding of 4 (dropdown_menu.dart:1530): 40 wide with a tap target that is
        // shrunk, as on the desktops, but 48 on every platform with Material 3 Expressive
        // (generated/icon_button_defaults_m3e.g.dart:267, 270), as Compose's trailing icon is
        // (internal/TextFieldImpl.kt:378, InteractiveComponentSize.kt:268)
        fuzzyCompare(start(menu.buttonItem), 300 - (touch || data.variant === Theme.Material3Expressive ? 52 : 44), 0.01);
    }

    // 48 for an entry on every platform (dropdown_menu.dart:1814)
    function test_menuHeight() {
        const menu = createStage().menu;
        menu.menuHeight = 100;
        openSettled(menu);
        compare(menu.menu.height, 100);
        menu.close();
        tryCompare(menu.menu, "visible", false);
        menu.menuHeight = 0;
        openSettled(menu);
        compare(menu.menu.height, 4 * 48 + 16);
    }

    function test_place() {
        const menu = createStage().menu;
        menu.alignmentOffset = Qt.point(10, 5);
        openSettled(menu);
        const ground = menu.menu.background;
        fuzzyCompare(xOf(ground), 50, 0.01);
        fuzzyCompare(ground.mapToItem(testCase, 0, 0).y, 100 + menu.height + 5, 0.01);
    }

    // To the edge of the window, and as high as that at most (dropdown_menu.dart:1319)
    function test_theWindowsEdge() {
        const stage = createStage();
        const menu = stage.menu;
        menu.dropdownMenuEntries = many(20);
        menu.x = 600 - menu.width;
        menu.alignmentOffset = Qt.point(30, 0);
        openSettled(menu);
        const ground = menu.menu.background;
        const at = ground.mapToItem(null, 0, 0);
        const window = testCase.Window.window;
        compare(ground.height, window.height);
        compare(at.y, 0);
        compare(at.x + ground.width, window.width);
    }

    function test_pressOpensAndCloses_data(): var {
        return [
            {
                tag: "the field",
                button: false
            },
            {
                tag: "the button",
                button: true
            }
        ];
    }

    function test_pressOpensAndCloses(data: var) {
        const menu = createStage().menu;
        const press = () => data.button ? mouseClick(menu.buttonItem) : clickField(menu);
        press();
        tryCompare(menu.menu, "opened", true);
        compare(menu.isOpen, true);
        compare(menu.buttonItem.icon.name, "arrow_drop_up");
        press();
        tryCompare(menu.menu, "visible", false);
        compare(menu.buttonItem.icon.name, "arrow_drop_down");
    }

    function test_openBeforeItIsComplete() {
        const stage = createStage();
        stage.menu.visible = false;
        const page = createTemporaryObject(openedComponent, stage);
        const menu = page.menu as DropdownMenu;
        compare(menu.isOpen, true);
        tryCompare(menu.menu, "opened", true);
        compare(labelsOf(menu), ["One", "Two"]);
        compare(menu.text, "Two");
        compare(markedOf(menu), 1);
        menu.close();
        tryCompare(menu.menu, "visible", false);
    }

    function test_disabled() {
        const stage = createStage();
        stage.menu.enabled = false;
        clickField(stage.menu);
        mouseClick(stage.menu.buttonItem);
        compare(stage.menu.isOpen, false);
    }

    function test_choose() {
        const stage = createStage();
        openSettled(stage.menu);
        mouseClick(entryOf(stage.menu, 1));
        compare(stage.menu.text, "Menu 1");
        compare(stage.chosen, [1]);
        tryCompare(stage.menu.menu, "visible", false);
        openSettled(stage.menu);
        compare(markedOf(stage.menu), 1);
        // a disabled one does nothing
        mouseClick(entryOf(stage.menu, 2));
        compare(stage.chosen, [1]);
        compare(stage.menu.isOpen, true);
    }

    // A long press is no tap: after 500 ms, and of a finger alone
    // (flutter 3.47.9: widgets/text_selection.dart:3699-3705)
    function test_heldPress_data(): var {
        return [
            {
                tag: "a finger, 300 ms",
                finger: true,
                held: 300,
                open: true
            },
            {
                tag: "a finger, 650 ms",
                finger: true,
                held: 650,
                open: false
            },
            {
                tag: "a mouse, 1000 ms",
                finger: false,
                held: 1000,
                open: true
            }
        ];
    }

    function test_heldPress(data: var) {
        const menu = createStage().menu;
        if (data.finger) {
            finger(menu.fieldItem, 20, 20, data.held);
        } else {
            mousePress(menu.fieldItem, 20, 20);
            wait(data.held);
            mouseRelease(menu.fieldItem, 20, 20);
        }
        compare(menu.isOpen, data.open);
    }

    // The source closes before it with All, after it with Self and with Return
    // (menu_anchor.dart:1374-1385; dropdown_menu.dart:1113-1118, 1207-1226)
    function test_theOrder_data(): var {
        return [
            {
                tag: "all",
                behavior: DropdownMenu.All,
                key: false,
                open: false
            },
            {
                tag: "self",
                behavior: DropdownMenu.Self,
                key: false,
                open: true
            },
            {
                tag: "Return",
                behavior: DropdownMenu.All,
                key: true,
                open: true
            },
            {
                tag: "Return, none",
                behavior: DropdownMenu.None,
                key: true,
                open: true
            }
        ];
    }

    function test_theOrder(data: var) {
        if (data.key)
            needKeys();
        const stage = createStage();
        const menu = stage.menu;
        menu.closeBehavior = data.behavior;
        const seen = [];
        menu.selected.connect(() => seen.push([menu.isOpen, menu.text]));
        menu.forceActiveFocus();
        openSettled(menu);
        if (data.key) {
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Down);
            keyClick(Qt.Key_Return);
        } else {
            mouseClick(entryOf(menu, 1));
        }
        compare(seen, [[data.open, "Menu 1"]]);
        compare(menu.isOpen, false);
    }

    // dropdown_menu_test.dart:3825-3914
    function test_closeBehavior_data(): var {
        return [
            {
                tag: "all",
                behavior: DropdownMenu.All,
                open: false
            },
            {
                tag: "self",
                behavior: DropdownMenu.Self,
                open: false
            },
            {
                tag: "none",
                behavior: DropdownMenu.None,
                open: true
            }
        ];
    }

    function test_closeBehavior(data: var) {
        const stage = createStage();
        stage.menu.closeBehavior = data.behavior;
        openSettled(stage.menu);
        mouseClick(entryOf(stage.menu, 1));
        compare(stage.chosen, [1]);
        compare(stage.menu.isOpen, data.open);
        if (!data.open)
            return;
        wait(50);
        compare(stage.menu.menu.opened, true);
        compare(markedOf(stage.menu), 1);
        mouseClick(entryOf(stage.menu, 3));
        compare(stage.chosen, [1, 3]);
    }

    // An app that opens it again in selected(): with All it has closed before
    // (menu_anchor.dart:1374-1385), with Self it closes after (dropdown_menu.dart:1113-1118)
    function test_openedAgainWhileChosen_data(): var {
        return [
            {
                tag: "all",
                behavior: DropdownMenu.All,
                open: true
            },
            {
                tag: "self",
                behavior: DropdownMenu.Self,
                open: false
            },
            {
                tag: "none",
                behavior: DropdownMenu.None,
                open: true
            }
        ];
    }

    function test_openedAgainWhileChosen(data: var) {
        const stage = createStage();
        const menu = stage.menu;
        menu.closeBehavior = data.behavior;
        menu.selected.connect(() => menu.open());
        openSettled(menu);
        mouseClick(entryOf(menu, 1));
        compare(stage.chosen, [1]);
        compare(menu.isOpen, data.open);
        if (data.open)
            tryCompare(menu.menu, "opened", true);
        else
            tryCompare(menu.menu, "visible", false);
        wait(50);
        compare(menu.isOpen, data.open);
    }

    function test_pressBesideCloses() {
        const menu = createStage().menu;
        openSettled(menu);
        mouseClick(testCase, 550, 550);
        tryCompare(menu.menu, "visible", false);
    }

    function test_initialSelection() {
        const stage = createStage();
        const menu = stage.menu;
        menu.initialSelection = 3;
        compare(menu.text, "Item 3");
        openSettled(menu);
        compare(markedOf(menu), 0 + 3);
        menu.close();
        menu.initialSelection = 7;
        compare(menu.text, "Item 3");
        menu.initialSelection = 1;
        compare(menu.text, "Menu 1");
        compare(stage.chosen, []);
    }

    // It is searched for at once (dropdown_menu.dart:879-889, 1250-1261)
    function test_initialSelectionWhileOpen() {
        const menu = createStage().menu;
        menu.initialSelection = 0;
        openSettled(menu);
        compare(markedOf(menu), 0);
        menu.initialSelection = 1;
        compare(markedOf(menu), 1);
    }

    // A Return in the field that was never open chooses it (dropdown_menu.dart:1207-1216)
    function test_returnWhileClosed_data(): var {
        return [
            {
                tag: "Return",
                key: Qt.Key_Return,
                modifiers: Qt.NoModifier
            },
            {
                tag: "Enter",
                key: Qt.Key_Enter,
                modifiers: Qt.KeypadModifier
            }
        ];
    }

    function test_returnWhileClosed(data: var) {
        needKeys();
        const stage = createStage();
        stage.menu.initialSelection = 3;
        stage.menu.forceActiveFocus();
        keyClick(data.key, data.modifiers);
        compare(stage.chosen, [3]);
        compare(stage.menu.isOpen, false);
    }

    // dropdown_menu.dart:828-830 compares null with null
    function test_nullIsTheFirstSelection() {
        const entries = [entry({
                value: 1,
                label: "One"
            }), entry({
                value: null,
                label: "None"
            })];
        const stage = createStage();
        compare(createBare(stage, {
            dropdownMenuEntries: entries
        }).text, "None");
        compare(createBare(stage, {
            dropdownMenuEntries: entries,
            initialSelection: 1
        }).text, "One");
        // an entry that was given no value has none
        compare(createBare(stage, {
            dropdownMenuEntries: [entry({
                    label: "Without"
                })]
        }).text, "");
    }

    // The source's MenuController.open() leaves the entries as they are, a tap shows all
    // (dropdown_menu.dart:1189-1205)
    function test_openKeepsTheFilter() {
        needKeys();
        const menu = createStage().menu;
        menu.enableFilter = true;
        menu.forceActiveFocus();
        type("menu");
        keyClick(Qt.Key_Escape);
        tryCompare(menu.menu, "visible", false);
        menu.open();
        compare(labelsOf(menu), ["Menu 1"]);
        menu.close();
        tryCompare(menu.menu, "visible", false);
        mouseClick(menu.buttonItem);
        compare(labelsOf(menu).length, 4);
    }

    // The menu is scrolled to its beginning when it opens, and by a search alone: not by the arrow
    // keys (dropdown_menu.dart:1141-1179, 1250-1265)
    function test_whatScrolls() {
        needKeys();
        const menu = createStage().menu;
        menu.dropdownMenuEntries = many(20);
        menu.menuHeight = 150;
        menu.forceActiveFocus();
        openSettled(menu);
        const list = menu.menu.entryList;
        list.contentY = 200;
        menu.close();
        tryCompare(menu.menu, "visible", false);
        openSettled(menu);
        compare(list.contentY, 0);
        keyClick(Qt.Key_Up);
        compare(markedOf(menu), 19);
        compare(menu.text, "Entry t.");
        wait(50);
        compare(list.contentY, 0);
    }

    // The text that an app writes is what the next letter is compared with
    // (flutter 3.47.9: widgets/editable_text.dart:4764-4766)
    function test_textOfTheApp() {
        needKeys();
        const menu = createStage().menu;
        menu.forceActiveFocus();
        type("m");
        compare(menu.isOpen, true);
        menu.close();
        menu.text = "";
        compare(menu.isOpen, false);
        type("m");
        compare(menu.isOpen, true);
        compare(markedOf(menu), 0);
    }

    // dropdown_menu_test.dart:1496-1552, 2002-2041
    function test_arrows() {
        needKeys();
        const stage = createStage();
        const menu = stage.menu;
        clickField(menu);
        compare(menu.fieldItem.activeFocus, true);
        compare(markedOf(menu), -1);
        const wayDown = [[0, "Item 0"], [1, "Menu 1"], [3, "Item 3"], [0, "Item 0"]];
        for (const [index, text] of wayDown) {
            keyClick(Qt.Key_Down);
            compare(markedOf(menu), index);
            compare(menu.text, text);
            compare(menu.fieldItem.cursorPosition, text.length);
        }
        keyClick(Qt.Key_Up);
        compare(markedOf(menu), 3);
        compare(stage.chosen, []);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, [3]);
        compare(menu.text, "Item 3");
        compare(menu.isOpen, false);
        compare(menu.fieldItem.activeFocus, true);
        compare(stage.passed, []);
    }

    function test_arrowsWhileClosed() {
        needKeys();
        const stage = createStage();
        stage.menu.forceActiveFocus();
        keyClick(Qt.Key_Down);
        compare(stage.menu.text, "");
        compare(stage.menu.isOpen, false);
        compare(stage.passed, []);
    }

    // dropdown_menu_test.dart:1732-1754, 1831-1857, 2915-2938
    function test_search() {
        needKeys();
        const stage = createStage();
        const menu = stage.menu;
        menu.forceActiveFocus();
        type("m");
        compare(menu.isOpen, true);
        compare(markedOf(menu), 0);
        type("e");
        // "Item 0" has no "me", the next that has it is taken
        compare(markedOf(menu), 1);
        type("x");
        compare(markedOf(menu), -1);
        compare(labelsOf(menu).length, 4);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, [null]);
        compare(menu.isOpen, false);
    }

    function test_searchScrollsToTheTop() {
        needKeys();
        const stage = createStage();
        const many = [];
        for (let i = 0; i < 20; ++i)
            many.push(entryComponent.createObject(stage, {
                value: i,
                label: `Entry ${String.fromCharCode(97 + i)}.`
            }));
        stage.menu.dropdownMenuEntries = many;
        stage.menu.menuHeight = 150;
        stage.menu.forceActiveFocus();
        type("k.");
        compare(markedOf(stage.menu), 10);
        const list = stage.menu.menu.entryList;
        const found = entryOf(stage.menu, 10);
        tryVerify(() => Math.abs(found.mapToItem(list, 0, 0).y) < 0.01);
    }

    function test_noSearch() {
        needKeys();
        const menu = createStage().menu;
        menu.enableSearch = false;
        menu.forceActiveFocus();
        type("m");
        compare(menu.isOpen, true);
        compare(markedOf(menu), -1);
    }

    function test_ownSearch() {
        needKeys();
        const menu = createStage().menu;
        menu.searchCallback = (entries, text) => entries.findIndex(entry => entry.label === text);
        menu.forceActiveFocus();
        type("Menu ");
        compare(markedOf(menu), -1);
        type("1");
        compare(markedOf(menu), 1);
        menu.searchCallback = () => null;
        type("2");
        compare(markedOf(menu), -1);
    }

    // dropdown_menu_test.dart:2124-2201, 3653-3697
    function test_filter() {
        needKeys();
        const stage = createStage();
        const menu = stage.menu;
        menu.enableFilter = true;
        clickField(menu);
        compare(labelsOf(menu).length, 4);
        type("menu");
        compare(labelsOf(menu), ["Menu 1"]);
        compare(markedOf(menu), 0);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, [1]);
        compare(menu.text, "Menu 1");
        tryCompare(menu.menu, "visible", false);
        // all again, although there is a text
        clickField(menu);
        compare(labelsOf(menu).length, 4);
        compare(markedOf(menu), 1);
        type("x");
        compare(labelsOf(menu), []);
        compare(menu.isOpen, true);
        keyClick(Qt.Key_Down);
        compare(markedOf(menu), -1);
        keyClick(Qt.Key_Backspace);
        compare(labelsOf(menu), ["Menu 1"]);
    }

    function test_ownFilter() {
        needKeys();
        const menu = createStage().menu;
        menu.enableFilter = true;
        menu.filterCallback = (entries, text) => entries.filter(entry => entry.label.startsWith(text));
        menu.forceActiveFocus();
        type("I");
        compare(labelsOf(menu), ["Item 0", "Item 2", "Item 3"]);
        keyClick(Qt.Key_Backspace);
        type("i");
        compare(labelsOf(menu), []);
    }

    function test_chosenAmongFiltered() {
        needKeys();
        const stage = createStage();
        stage.menu.enableFilter = true;
        stage.menu.forceActiveFocus();
        type("3");
        tryCompare(stage.menu.menu, "opened", true);
        mouseClick(entryOf(stage.menu, 0));
        compare(stage.chosen, [3]);
        compare(stage.menu.text, "Item 3");
    }

    // dropdown_menu_test.dart:4099-4185
    function test_escape_data(): var {
        return [
            {
                tag: "the field has the focus",
                platform: Theme.MacOS
            },
            {
                tag: "it takes none",
                platform: Theme.IOS
            }
        ];
    }

    function test_escape(data: var) {
        needKeys();
        const stage = createStage({
            platform: data.platform
        });
        clickField(stage.menu);
        tryCompare(stage.menu.menu, "opened", true);
        keyClick(Qt.Key_Escape);
        compare(stage.menu.isOpen, false);
        compare(stage.passed, []);
        keyClick(Qt.Key_Escape);
        compare(stage.passed, [Qt.Key_Escape]);
    }

    // dropdown_menu_test.dart:2516-2603
    function test_focusable_data(): var {
        return [
            {
                tag: "macos",
                platform: Theme.MacOS,
                asked: undefined,
                focusable: true
            },
            {
                tag: "ios",
                platform: Theme.IOS,
                asked: undefined,
                focusable: false
            },
            {
                tag: "android",
                platform: Theme.Android,
                asked: undefined,
                focusable: false
            },
            {
                tag: "ios, asked for",
                platform: Theme.IOS,
                asked: true,
                focusable: true
            },
            {
                tag: "macos, declined",
                platform: Theme.MacOS,
                asked: false,
                focusable: false
            }
        ];
    }

    function test_focusable(data: var) {
        needKeys();
        const stage = createStage({
            platform: data.platform
        });
        const menu = stage.menu;
        menu.requestFocusOnTap = data.asked;
        compare(menu.fieldItem.readOnly, !data.focusable);
        clickField(menu);
        compare(menu.fieldItem.activeFocus, data.focusable);
        // the keys are heard either way
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Down);
        compare(menu.text, "Menu 1");
        keyClick(Qt.Key_Return);
        compare(stage.chosen, [1]);
    }

    // dropdown_menu_test.dart:5003-5207
    function test_selectOnly() {
        needKeys();
        const stage = createStage();
        const menu = stage.menu;
        menu.selectOnly = true;
        menu.forceActiveFocus();
        compare(menu.fieldItem.activeFocus, true);
        type("m");
        compare(menu.text, "");
        compare(menu.isOpen, false);
        keyClick(Qt.Key_Return);
        compare(menu.isOpen, true);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, [0]);
        compare(menu.isOpen, false);
        compare(menu.fieldItem.selectedText, "");
    }

    // Focus scopes around the menu change nothing: no loss is heard, and the keys go on
    function test_focusStays_data(): var {
        return [
            {
                tag: "in the page",
                scope: null
            },
            {
                tag: "in a FocusScope",
                scope: scopeComponent
            },
            {
                tag: "in a StackView",
                scope: stackComponent
            }
        ];
    }

    function test_focusStays(data: var) {
        needKeys();
        const stage = createStage();
        const menu = stage.menu;
        if (data.scope !== null) {
            const scope = createTemporaryObject(data.scope, stage) as Item;
            menu.parent = (scope as StackView)?.currentItem ?? scope;
        }
        clickField(menu);
        compare(menu.fieldItem.activeFocus, true);
        const losses = createTemporaryObject(spyComponent, testCase, {
            target: menu.fieldItem,
            signalName: "activeFocusChanged"
        }) as SignalSpy;
        tryCompare(menu.menu, "opened", true);
        keyClick(Qt.Key_Down);
        mouseMove(entryOf(menu, 1));
        mouseMove(entryOf(menu, 3));
        compare(menu.menu.currentIndex, -1);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, [1]);
        tryCompare(menu.menu, "visible", false);
        type("x");
        compare(menu.text, "Menu 1x");
        keyClick(Qt.Key_Escape);
        tryCompare(menu.menu, "visible", false);
        compare(menu.fieldItem.activeFocus, true);
        compare(losses.count, 0);
        stage.other.forceActiveFocus();
        compare(losses.count, 1);
    }

    function test_theButtonsKeys() {
        needKeys();
        const stage = createStage({
            platform: Theme.IOS
        });
        const menu = stage.menu;
        menu.buttonItem.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Return);
        compare(menu.isOpen, true);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Return);
        compare(stage.chosen, [0]);
        compare(menu.isOpen, false);
    }

    // The button is no part of what is edited
    function test_keysAtTheButtonDoNotEdit() {
        needKeys();
        const stage = createStage();
        const menu = stage.menu;
        menu.initialSelection = 1;
        menu.buttonItem.forceActiveFocus(Qt.TabFocusReason);
        type("x");
        keyClick(Qt.Key_Backspace);
        keyClick(Qt.Key_Delete);
        keySequence(StandardKey.Undo);
        compare(menu.text, "Menu 1");
        compare(menu.isOpen, false);
        compare(menu.buttonItem.activeFocus, true);
        // what edits nothing goes on to the page
        stage.passed = [];
        keyClick(Qt.Key_Escape);
        keyClick(Qt.Key_F5);
        compare(stage.passed, [Qt.Key_Escape, Qt.Key_F5]);
        keyClick(Qt.Key_Space);
        compare(menu.isOpen, true);
        keyClick(Qt.Key_Escape);
        compare(menu.isOpen, false);
    }

    // The field and the button are both stops of the Tab key on a desktop, an open menu is none
    function test_tab() {
        needKeys();
        const stage = createStage();
        const menu = stage.menu;
        stage.other.forceActiveFocus();
        keyClick(Qt.Key_Tab);
        compare(menu.fieldItem.activeFocus, true);
        menu.open();
        keyClick(Qt.Key_Tab);
        compare(menu.menu.currentIndex, -1);
        compare(entryOf(menu, 0).activeFocus, false);
        if (Application.styleHints.tabFocusBehavior === Qt.TabFocusAllControls)
            compare(menu.buttonItem.activeFocus, true);
        else
            compare(stage.other.activeFocus, true);
    }

    function test_entriesChange() {
        const stage = createStage();
        const menu = stage.menu;
        menu.text = "Item 0";
        openSettled(menu);
        const other = entryComponent.createObject(stage, {
            value: 9,
            label: "R&D"
        }) as DropdownMenuEntry;
        menu.dropdownMenuEntries = [other];
        compare(labelsOf(menu), ["R&D"]);
        compare((entryOf(menu, 0).labelItem as Text).text, "R&D");
        compare(markedOf(menu), -1);
        waitForRendering(testCase);
        mouseClick(entryOf(menu, 0));
        compare(menu.text, "R&D");
        compare(stage.chosen, [9]);
    }

    function test_colors() {
        const stage = createStage();
        const menu = stage.menu;
        const scheme = stage.Theme.colorScheme;
        verify(Qt.colorEqual(menu.buttonItem.color, scheme.onSurfaceVariant));
        menu.initialSelection = 1;
        openSettled(menu);
        verify(Qt.colorEqual(menu.buttonItem.color, scheme.onSurfaceVariant));
        verify(Qt.colorEqual((entryOf(menu, 1).markItem as Rectangle).color, Qt.alpha(scheme.onSurface, 0.12)));
        menu.errorText = "Wrong";
        verify(Qt.colorEqual(menu.buttonItem.color, scheme.error));
    }

    // The hover and the press of the button are primary while the menu is open, and never the color of
    // an error (generated/icon_button_defaults_m3.g.dart:40-66)
    function test_theInkOfTheButton() {
        const menu = createStage().menu;
        const scheme = menu.Theme.colorScheme;
        const ink = menu.buttonItem.background as ButtonContainer;
        const has = color => Qt.colorEqual(ink.overlayColor, color) && Qt.colorEqual(ink.pressedOverlayColor, color);
        menu.errorText = "Wrong";
        verify(has(scheme.onSurfaceVariant));
        openSettled(menu);
        verify(has(scheme.primary));
        menu.close();
        verify(has(scheme.onSurfaceVariant));
    }

    // dropdown_menu.dart:1053-1066
    function test_theInkOfTheHighlight() {
        const menu = createStage().menu;
        menu.initialSelection = 1;
        openSettled(menu);
        const inkOf = index => entryOf(menu, index).background as MenuPanelInk;
        compare(inkOf(1).hoverOpacity, 0.1);
        compare(inkOf(0).hoverOpacity, 0.08);
        menu.initialSelection = 0;
        compare(inkOf(1).hoverOpacity, 0.08);
        compare(inkOf(0).hoverOpacity, 0.1);
    }

    // Material 3 Expressive: the highlight has the shape of the entry's container
    function test_expressive() {
        const menu = createStage({
            variant: Theme.Material3Expressive
        }).menu;
        menu.initialSelection = 0;
        openSettled(menu);
        const entry = entryOf(menu, 0);
        const mark = entry.markItem as Rectangle;
        compare(mark.visible, true);
        compare(mark.x, 4);
        compare(mark.width, entry.width - 8);
        compare(mark.topLeftRadius, (entry.containerItem as Rectangle).topLeftRadius);
        compare(menu.menu.width, menu.width);
    }
}
