// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Templates as T
import QtTest
import Material3

// MenuAnchor and the submenus of a menu: sizes, places, opening by a mouse, a click and the keys
// in both reading directions, closing of the whole chain, the focus, and what the entries show.
// The numbers are the source's (menu_anchor.dart, generated/menu_defaults_m3.g.dart); the places
// at the edges as numbers are in tst_menupanel.cpp.
TestCase {
    id: testCase

    property bool activationLost: false

    // see tst_menu.qml
    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    component TestScene: Item {
        id: sceneRoot

        property int platform: Theme.IOS
        property int brightness: Theme.Light
        property int variant: Theme.Material3
        property int belowPresses: 0
        property int chosen: 0
        property int opens: 0
        property int closes: 0
        property alias anchor: menuAnchor
        property alias button: anchorButton
        property alias menu: anchored
        property alias first: firstItem
        property alias check: checkItem
        property alias byName: nameItem
        property alias bySize: sizeItem
        property alias sub: submenu
        property alias subFirst: subFirstItem
        property alias subSub: submenu2
        property alias deep: deepItem
        property alias plainMenu: popupMenu
        property alias plainSub: popupSubmenu

        anchors.fill: parent
        Theme.platform: sceneRoot.platform
        Theme.brightness: sceneRoot.brightness
        Theme.styleVariant: sceneRoot.variant
        Theme.fontFamily: roboto.name

        MouseArea {
            anchors.fill: parent
            onPressed: ++sceneRoot.belowPresses
        }

        MenuAnchor {
            id: menuAnchor

            x: 40
            y: 40
            onOpened: ++sceneRoot.opens
            onClosed: ++sceneRoot.closes

            menu: Menu {
                id: anchored

                MenuItem {
                    id: firstItem

                    icon.name: "edit"
                    action: Action {
                        text: "&Rename"
                        shortcut: "Ctrl+R"
                        onTriggered: ++sceneRoot.chosen
                    }
                }

                MenuItem {
                    id: checkItem

                    text: "Hidden files"
                    checkable: true
                }

                MenuItem {
                    id: nameItem

                    text: "By name"
                    checkable: true
                    checked: true
                    ButtonGroup.group: order
                }

                MenuItem {
                    id: sizeItem

                    text: "By size"
                    checkable: true
                    ButtonGroup.group: order
                }

                Menu {
                    id: submenu

                    title: "Move to"

                    MenuItem {
                        id: subFirstItem

                        text: "Archive"
                        onTriggered: ++sceneRoot.chosen
                    }

                    Menu {
                        id: submenu2

                        title: "More"

                        MenuItem {
                            id: deepItem

                            text: "Deep"
                            onTriggered: ++sceneRoot.chosen
                        }
                    }
                }

                MenuItem {
                    text: "Last"
                    enabled: false
                }
            }

            FilledButton {
                id: anchorButton

                text: "Edit"
                onClicked: menuAnchor.toggle()
            }
        }

        ButtonGroup {
            id: order
        }

        Menu {
            id: popupMenu

            MenuItem {
                text: "Plain"
            }

            Menu {
                id: popupSubmenu

                title: "Sub"

                MenuItem {
                    text: "In it"
                }
            }
        }
    }

    Component {
        id: sceneComponent

        TestScene {}
    }

    Component {
        id: groupedMenu

        Menu {
            MenuGroup {
                MenuItem {
                    text: "One"
                }

                MenuItem {
                    text: "Two"
                }
            }

            Menu {
                title: "Sub"

                MenuGroup {
                    MenuItem {
                        text: "Three"
                    }
                }

                MenuGroup {
                    MenuItem {
                        text: "Four"
                    }
                }
            }
        }
    }

    Component {
        id: twoSubmenus

        Menu {
            id: outer
            property int chosen: 0

            MenuItem {
                text: "Plain"
            }

            Menu {
                title: "First"

                MenuItem {
                    text: "One"
                    onTriggered: ++outer.chosen
                }

                Menu {
                    title: "Deeper"

                    MenuItem {
                        text: "Two"
                        onTriggered: ++outer.chosen
                    }
                }
            }

            Menu {
                title: "Second"

                MenuItem {
                    text: "Three"
                }
            }

            Menu {
                title: "Empty"
            }
        }
    }

    Component {
        id: emptyLoader

        Loader {}
    }

    Component {
        id: pageOfAMenu

        Item {
            property alias menu: pageMenu

            width: 640
            height: 480

            Menu {
                id: pageMenu

                MenuItem {
                    text: "Plain"
                }

                Menu {
                    title: "Sub"

                    MenuItem {
                        text: "One"
                    }
                }
            }
        }
    }

    Component {
        id: scrolledAnchor

        Flickable {
            property alias anchor: movedAnchor
            property alias menu: movedMenu

            width: 640
            height: 480
            contentWidth: 640
            contentHeight: 2000

            MenuAnchor {
                id: movedAnchor

                x: 40
                y: 400

                menu: Menu {
                    id: movedMenu

                    Theme.platform: Theme.IOS

                    MenuItem {
                        text: "One"
                    }

                    MenuItem {
                        text: "Two"
                    }
                }

                Item {
                    width: 80
                    height: 40
                }
            }
        }
    }

    Component {
        id: focusScope

        FocusScope {}
    }

    Component {
        id: pageOfAnAnchor

        Item {
            id: page

            property int variant: Theme.Material3
            property int closes: 0
            property alias field: pageField
            property alias anchor: pageAnchor

            width: 640
            height: 480
            Theme.styleVariant: page.variant

            TextField {
                id: pageField

                y: 300
            }

            MenuAnchor {
                id: pageAnchor

                x: 40
                y: 40
                onClosed: ++page.closes

                Item {
                    width: 80
                    height: 40
                }
            }
        }
    }

    Component {
        id: fieldsInASubmenu

        Menu {
            property alias sub: subWithFields
            property alias field: subField
            property alias slider: subSlider

            Menu {
                id: subWithFields

                title: "Sub"

                MenuItem {
                    text: "One"
                }

                TextField {
                    id: subField

                    text: "ab"
                }

                Slider {
                    id: subSlider

                    value: 0.5
                    stepSize: 0.1
                }
            }
        }
    }

    FontLoader {
        id: roboto

        source: "../../../tools/golden/fonts/Roboto-Medium.ttf"
    }

    Connections {
        function onActiveChanged() {
            if (!testCase.Window.active)
                testCase.activationLost = true;
        }

        target: testCase.Window.window
    }

    name: "MenuAnchor"
    when: windowShown
    width: 640
    height: 480
    visible: true

    property TestScene lastScene: null

    function init() {
        testCase.activationLost = false;
        failOnWarning(/TypeError|ReferenceError|[Bb]inding loop/);
        mouseMove(testCase, 630, 470);
    }

    function createScene(properties: var): TestScene {
        const scene = createTemporaryObject(sceneComponent, testCase, properties ?? {}) as TestScene;
        verify(scene);
        testCase.lastScene = scene;
        waitForRendering(scene);
        return scene;
    }

    // A menu that is destroyed while it is open leaves behind in the window's overlay which item had
    // the focus before it, and the menu of the next test gives it to that (Qt 6.11.3:
    // qquickpopup.cpp, prepareEnterTransition(), finalizeExitTransition())
    function cleanup() {
        const menu = testCase.lastScene?.anchor?.menu ?? null;
        if (menu === null)
            return;
        menu.close();
        tryCompare(menu, "visible", false);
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

    function box(item: Item): rect {
        return item.mapToItem(testCase, 0, 0, item.width, item.height);
    }

    // A Text keeps a color in 8 bits
    function isFaint(color: color, full: color): bool {
        return Math.abs(color.a - 0.38) < 1 / 255 && Qt.colorEqual(Qt.alpha(color, 1), full);
    }

    function openSettled(scene: TestScene) {
        scene.anchor.open();
        tryCompare(scene.menu, "opened", true);
        waitForRendering(testCase);
    }

    function entryOf(menu: T.Menu): MenuItem {
        return menu.parent as MenuItem;
    }

    // The menu of twoSubmenus in an anchor of its own, open
    function openTwo(variant: int): Menu {
        const scene = createScene({
            variant: variant
        });
        const menu = createTemporaryObject(twoSubmenus, scene.anchor) as Menu;
        scene.anchor.menu = menu;
        scene.anchor.open();
        tryCompare(menu, "opened", true);
        waitForRendering(testCase);
        return menu;
    }

    function subOf(menu: T.Menu, index: int): Menu {
        return (menu.itemAt(index) as MenuItem).subMenu as Menu;
    }

    function tap(item: Item, x: real, y: real) {
        const touch = touchEvent(item);
        touch.press(0, item, x, y).commit();
        touch.release(0, item, x, y).commit();
    }

    function levels(): var {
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

    function hover(item: Item) {
        mouseMove(item, item.width / 2 - 1, item.height / 2);
        mouseMove(item, item.width / 2, item.height / 2);
    }

    function test_opensBelowItsAnchor() {
        const scene = createScene({});
        compare(scene.anchor.width, scene.button.width);
        compare(scene.anchor.isOpen, false);
        openSettled(scene);
        compare(scene.anchor.isOpen, true);
        compare(scene.opens, 1);
        const menu = box(scene.menu.background);
        fuzzyCompare(menu.x, 40, 0.01);
        fuzzyCompare(menu.y, 40 + scene.anchor.height, 0.01);
        // six entries of 48 and 8 above and below them (menu_defaults_m3.g.dart:131, 245-249)
        fuzzyCompare(menu.height, 6 * 48 + 16, 0.01);
        fuzzyCompare(box(scene.first).y, menu.y + 8, 0.01);
        scene.anchor.close();
        tryCompare(scene.menu, "visible", false);
        compare(scene.closes, 1);
        compare(scene.anchor.isOpen, false);
    }

    function test_opensAtOnce() {
        const scene = createScene({});
        scene.anchor.open();
        compare(scene.menu.motionTime, 1);
    }

    function test_asWideAsItsWidestEntry() {
        const scene = createScene({});
        openSettled(scene);
        let widest = 0;
        for (let i = 0; i < scene.menu.count; ++i)
            widest = Math.max(widest, scene.menu.itemAt(i).implicitWidth);
        // no steps of 56 (popup_menu.dart:49)
        fuzzyCompare(scene.menu.width, widest, 0.01);
        fuzzyCompare(scene.first.width, widest, 0.01);
    }

    function test_theOffsetAndAPoint() {
        const scene = createScene({});
        scene.menu.alignmentOffset = Qt.point(10, 5);
        openSettled(scene);
        fuzzyCompare(box(scene.menu.background).x, 50, 0.01);
        fuzzyCompare(box(scene.menu.background).y, 45 + scene.anchor.height, 0.01);
        scene.anchor.openAt(30, 20);
        fuzzyCompare(box(scene.menu.background).x, 70, 0.01);
        fuzzyCompare(box(scene.menu.background).y, 60, 0.01);
    }

    function test_density_data(): var {
        return [
            {
                tag: "ios",
                platform: Theme.IOS,
                height: 48,
                padding: 12
            },
            {
                tag: "macos",
                platform: Theme.MacOS,
                height: 40,
                padding: 8
            }
        ];
    }

    function test_density(data: var) {
        const scene = createScene({
            platform: data.platform
        });
        openSettled(scene);
        compare(scene.first.height, data.height);
        compare(scene.first.leftPadding, data.padding);
        const icon = box(scene.first.iconItem);
        fuzzyCompare(icon.x, 40 + data.padding, 0.01);
        compare(icon.width, 24);
        // the gap is 12 and 8 too (menu_anchor.dart: _MenuItemLabel)
        fuzzyCompare(box(scene.first.labelItem).x, 40 + 2 * data.padding + 24, 0.01);
    }

    function test_textScale() {
        const scene = createScene({});
        scene.Theme.textScale = 2;
        openSettled(scene);
        compare(scene.first.leftPadding, 8);
        compare(scene.first.height, 48);
    }

    function test_whatTheEntriesShow() {
        const scene = createScene({
            platform: Theme.MacOS
        });
        openSettled(scene);
        compare((scene.first.labelItem as Label).text, "Rename");
        compare((scene.first.trailingLabelItem as Label).text, "\u2318 R");
        verify(scene.check.toggleItem !== null);
        compare(scene.check.toggleItem.width, 18);
        compare(MenuParts.isExclusive(scene.check), false);
        compare(MenuParts.isExclusive(scene.byName), true);
        const entry = entryOf(scene.sub);
        compare((entry.labelItem as Label).text, "Move to");
        compare((entry.arrowItem as Icon).name, "arrow_right");
        const arrow = box(entry.arrowItem);
        const whole = box(entry);
        fuzzyCompare(arrow.x + arrow.width, whole.x + whole.width - 8, 0.01);
        compare(scene.first.arrowItem, null);
        const last = scene.menu.itemAt(5) as MenuItem;
        verify(isFaint((last.labelItem as Label).color, scene.Theme.colorScheme.onSurface));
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
        openSettled(scene);
        const scheme = scene.Theme.colorScheme;
        verify(Qt.colorEqual((scene.first.labelItem as Label).color, scheme.onSurface));
        verify(Qt.colorEqual((scene.first.iconItem as Icon).color, scheme.onSurfaceVariant));
        verify(Qt.colorEqual((entryOf(scene.sub).arrowItem as Icon).color, scheme.onSurfaceVariant));
    }

    function test_checkingClosesAndToggles() {
        const scene = createScene({});
        openSettled(scene);
        mouseClick(scene.check);
        skipIfActivationLost();
        compare(scene.check.checked, true);
        tryCompare(scene.menu, "visible", false);
        openSettled(scene);
        mouseClick(scene.bySize);
        compare(scene.bySize.checked, true);
        compare(scene.byName.checked, false);
    }

    function test_hoverOpensTheSubmenuAtOnce_data(): var {
        return [
            {
                tag: "left to right",
                mirrored: false
            },
            {
                tag: "right to left",
                mirrored: true
            }
        ];
    }

    function test_hoverOpensTheSubmenuAtOnce(data: var) {
        const scene = createScene({});
        const overlay = scene.T.Overlay.overlay;
        overlay.LayoutMirroring.enabled = data.mirrored;
        overlay.LayoutMirroring.childrenInherit = data.mirrored;
        scene.anchor.x = 240;
        openSettled(scene);
        compare(scene.menu.mirrored, data.mirrored);
        const entry = entryOf(scene.sub);
        hover(entry);
        // well before the 225 ms of the template
        tryCompare(scene.sub, "visible", true, 150);
        const parent = box(entry);
        const sub = box(scene.sub.background);
        fuzzyCompare(data.mirrored ? sub.x + sub.width : sub.x, data.mirrored ? parent.x : parent.x + parent.width, 0.01);
        // the first entry is level with it
        fuzzyCompare(box(scene.subFirst).y, parent.y, 0.01);
        compare(scene.sub.currentIndex, -1);
        // another entry closes it
        hover(scene.first);
        tryCompare(scene.sub, "visible", false);
        compare(scene.menu.visible, true);
        overlay.LayoutMirroring.enabled = false;
        overlay.LayoutMirroring.childrenInherit = false;
    }

    function test_theOtherSideWithoutRoom() {
        const scene = createScene({});
        scene.anchor.x = 640 - 230;
        openSettled(scene);
        const entry = entryOf(scene.sub);
        hover(entry);
        tryCompare(scene.sub, "visible", true);
        const sub = box(scene.sub.background);
        fuzzyCompare(sub.x + sub.width, box(entry).x, 0.01);
    }

    function test_aClickInTheSubmenuClosesAll() {
        const scene = createScene({});
        openSettled(scene);
        hover(entryOf(scene.sub));
        tryCompare(scene.sub, "visible", true);
        mouseClick(scene.subFirst);
        skipIfActivationLost();
        compare(scene.chosen, 1);
        tryCompare(scene.sub, "visible", false);
        tryCompare(scene.menu, "visible", false);
    }

    function test_aTapOpensTheSubmenu() {
        const scene = createScene({});
        openSettled(scene);
        const touch = touchEvent(entryOf(scene.sub));
        touch.press(0).commit();
        touch.release(0).commit();
        tryCompare(scene.sub, "visible", true);
        compare(scene.menu.visible, true);
        compare(entryOf(scene.sub).highlighted, true);
    }

    // A finger leaves the current entry the focus, which is not seen then (ink_well.dart:1185-1191)
    function test_theFocusAfterAFinger() {
        const scene = createScene({});
        openSettled(scene);
        const entry = scene.first;
        const ink = entry.background as MenuPanelInk;
        keyClick(Qt.Key_Shift);
        hover(entry);
        tryCompare(ink, "focusShown", true);
        const touch = touchEvent(entry);
        touch.press(0, entry, 20, 20).commit();
        compare(entry.highlighted, true);
        compare(ink.focused, true);
        compare(ink.focusShown, false);
        keyClick(Qt.Key_Shift);
        compare(ink.focusShown, true);
        touch.release(0, entry, 20, 20).commit();
    }

    // What closes a submenu knows it by the current entry of its menu, which a tap does not make in
    // Qt's template (Qt 6.11.3: qquickmenu.cpp, onItemTriggered())
    function test_afterATapTheSubmenuGoesToo_data(): var {
        return [
            {
                tag: "a tap beside the menus",
                variant: Theme.Material3,
                entry: -1
            },
            {
                tag: "a tap on another entry",
                variant: Theme.Material3,
                entry: 0
            },
            {
                tag: "a tap beside the menus, Expressive",
                variant: Theme.Material3Expressive,
                entry: -1
            },
            {
                tag: "a tap on another entry, Expressive",
                variant: Theme.Material3Expressive,
                entry: 0
            }
        ];
    }

    function test_afterATapTheSubmenuGoesToo(data: var) {
        const menu = openTwo(data.variant);
        const first = subOf(menu, 1);
        const entry = menu.itemAt(1);
        tap(entry, 5, 5);
        tryCompare(first, "visible", true);
        const target = data.entry < 0 ? testCase : menu.itemAt(data.entry);
        tap(target, data.entry < 0 ? 600 : 5, data.entry < 0 ? 470 : 5);
        // with the menu, not after it
        verify(menu.closing || !menu.visible);
        verify(first.closing || !first.visible);
        tryCompare(menu, "visible", false);
        tryCompare(first, "visible", false);
    }

    function test_aTapOnTheEntryOfAnotherSubmenu_data(): var {
        return levels();
    }

    function test_aTapOnTheEntryOfAnotherSubmenu(data: var) {
        const menu = openTwo(data.variant);
        const first = subOf(menu, 1);
        const second = subOf(menu, 2);
        tap(menu.itemAt(1), 5, 5);
        tryCompare(first, "visible", true);
        tap(menu.itemAt(2), 5, 5);
        tryCompare(second, "visible", true);
        tryCompare(first, "visible", false);
        compare(second.visible, true);
        // and back while the second still fades
        tap(menu.itemAt(1), 5, 5);
        tap(menu.itemAt(2), 5, 5);
        tryCompare(second, "opened", true);
        tryCompare(first, "visible", false);
        menu.dismiss();
        tryCompare(second, "visible", false);
    }

    function test_leavingTheThirdLevel_data(): var {
        return levels();
    }

    function test_leavingTheThirdLevel(data: var) {
        const menu = openTwo(data.variant);
        needKeys();
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Down);
        skipIfActivationLost();
        const first = subOf(menu, 1);
        tryCompare(first, "opened", true);
        keyClick(Qt.Key_Right);
        compare(first.currentIndex, 0);
        keyClick(Qt.Key_Down);
        const deeper = subOf(first, 1);
        tryCompare(deeper, "opened", true);
        keyClick(Qt.Key_Right);
        compare(deeper.itemAt(0).activeFocus, true);
        keyClick(Qt.Key_Left);
        tryCompare(deeper, "visible", false);
        tryCompare(first.itemAt(1), "activeFocus", true);
        // the keys are in the second menu
        keyClick(Qt.Key_Up);
        compare(first.currentIndex, 0);
        compare(menu.currentIndex, 1);
        compare(first.visible, true);
        menu.dismiss();
        tryCompare(first, "visible", false);
    }

    function test_theMouseLeavesTheThirdLevel_data(): var {
        return levels();
    }

    function test_theMouseLeavesTheThirdLevel(data: var) {
        const menu = openTwo(data.variant);
        needKeys();
        const first = subOf(menu, 1);
        const deeper = subOf(first, 1);
        hover(menu.itemAt(1));
        tryCompare(first, "opened", true);
        hover(first.itemAt(1));
        tryCompare(deeper, "opened", true);
        hover(deeper.itemAt(0));
        tryCompare(deeper.itemAt(0), "activeFocus", true);
        hover(first.itemAt(0));
        tryCompare(deeper, "visible", false);
        compare(first.itemAt(0).activeFocus, true);
        keyClick(Qt.Key_Down);
        compare(first.currentIndex, 1);
        keyClick(Qt.Key_Escape);
        tryCompare(menu, "visible", false);
    }

    // The keys do not reach an entry of a menu that fades
    function test_returnTwice() {
        const menu = openTwo(Theme.Material3Expressive);
        needKeys();
        const first = subOf(menu, 1);
        hover(menu.itemAt(1));
        tryCompare(first, "opened", true);
        hover(first.itemAt(0));
        tryCompare(first.itemAt(0), "activeFocus", true);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Return);
        tryCompare(menu, "visible", false);
        compare(menu["chosen"], 1);
    }

    // The mouse comes back from the submenu to its entry (menu_anchor.dart:2279-2284)
    function test_theMouseIsBackAtTheEntry() {
        const menu = openTwo(Theme.Material3);
        needKeys();
        const first = subOf(menu, 1);
        const entry = menu.itemAt(1);
        hover(entry);
        tryCompare(first, "opened", true);
        hover(first.itemAt(0));
        tryCompare(first, "currentIndex", 0);
        hover(entry);
        tryCompare(first, "currentIndex", -1);
        compare(entry.activeFocus, true);
        wait(300);
        compare(first.visible, true);
        menu.dismiss();
        tryCompare(first, "visible", false);
    }

    // The source's SubmenuButton without children is disabled (menu_anchor.dart:2130)
    function test_anEmptySubmenu() {
        const menu = openTwo(Theme.Material3);
        const entry = menu.itemAt(3);
        const empty = subOf(menu, 3);
        compare(entry.enabled, false);
        // Qt enables the entry with its submenu, whatever is in that
        empty.enabled = false;
        compare(entry.enabled, false);
        empty.enabled = true;
        compare(entry.enabled, false);
        hover(entry);
        mouseClick(entry);
        // beyond the 225 ms of the template
        wait(300);
        compare(empty.visible, false);
        compare(menu.visible, true);
        empty.addItem(createTemporaryQmlObject("import Material3; MenuItem { text: 'New' }", menu) as MenuItem);
        compare(entry.enabled, true);
        empty.enabled = false;
        compare(entry.enabled, false);
        empty.enabled = true;
        compare(entry.enabled, true);
        menu.dismiss();
        tryCompare(menu, "visible", false);
    }

    // A submenu that is taken out of its menu outlives its entry, and is put in again
    function test_aSubmenuOutlivesItsEntry() {
        failOnWarning(/Menu|connect|null/);
        const scene = createScene({});
        const menu = createTemporaryObject(twoSubmenus, scene) as Menu;
        const sub = subOf(menu, 1);
        let gone = false;
        menu.itemAt(1).Component.destruction.connect(() => gone = true);
        compare(menu.takeMenu(1), sub);
        // the entry is still there and is destroyed later
        compare(gone, false);
        sub.enabled = false;
        sub.enabled = true;
        tryVerify(() => gone);
        sub.enabled = false;
        const one = sub.takeItem(0);
        sub.insertItem(0, one);
        menu.insertMenu(1, sub);
        const entry = menu.itemAt(1);
        compare(entry.enabled, false);
        sub.enabled = true;
        compare(entry.enabled, true);
        // and an entry outlives its submenu
        sub.destroy();
        tryCompare(entry, "subMenu", null);
        compare(entry.enabled, false);
    }

    // What takes keys in a submenu has its own Left and Right
    function test_fieldsInASubmenu() {
        const scene = createScene({});
        needKeys();
        const menu = createTemporaryObject(fieldsInASubmenu, scene.anchor);
        const sub = menu.sub as Menu;
        scene.anchor.menu = menu;
        scene.anchor.open();
        tryCompare(menu, "opened", true);
        waitForRendering(testCase);
        keyClick(Qt.Key_Down);
        tryCompare(sub, "opened", true);
        keyClick(Qt.Key_Right);
        compare(sub.itemAt(0).activeFocus, true);
        menu.field.forceActiveFocus();
        menu.field.cursorPosition = 2;
        keyClick(Qt.Key_Left);
        compare(menu.field.cursorPosition, 1);
        keyClick(Qt.Key_Left);
        compare(menu.field.cursorPosition, 0);
        keyClick(Qt.Key_Right);
        compare(menu.field.cursorPosition, 1);
        compare(menu.field.activeFocus, true);
        compare(sub.opened, true);
        menu.slider.forceActiveFocus();
        keyClick(Qt.Key_Left);
        fuzzyCompare(menu.slider.value, 0.4, 0.001);
        keyClick(Qt.Key_Right);
        fuzzyCompare(menu.slider.value, 0.5, 0.001);
        compare(menu.slider.activeFocus, true);
        compare(sub.opened, true);
        menu.dismiss();
        tryCompare(sub, "visible", false);
    }

    // The keys through an anchor's menu and its submenus, and what is open and has the focus after
    // each
    function walk(holder: Item, variant: int): var {
        const page = createTemporaryObject(pageOfAnAnchor, holder, {
            variant: variant
        });
        const menu = createTemporaryObject(twoSubmenus, page.anchor) as Menu;
        page.anchor.menu = menu;
        const first = subOf(menu, 1);
        const deeper = subOf(first, 1);
        const notes = [];
        const note = what => notes.push([what, page.closes, page.field.activeFocus, menu.visible, first.visible, deeper.visible, menu.currentIndex, first.currentIndex, deeper.currentIndex].join(" "));
        page.field.forceActiveFocus();
        note("before");
        page.anchor.open();
        tryCompare(menu, "opened", true);
        note("open");
        for (const key of [Qt.Key_Down, Qt.Key_Down, Qt.Key_Right, Qt.Key_Left, Qt.Key_Right, Qt.Key_Down, Qt.Key_Right, Qt.Key_Left, Qt.Key_Right]) {
            keyClick(key);
            // beyond the springs of a menu with Material 3 Expressive
            wait(variant === Theme.Material3 ? 50 : 500);
            note(key);
            compare(menu.visible, true);
            compare(page.closes, 0);
        }
        compare(deeper.itemAt(0).activeFocus, true);
        keyClick(Qt.Key_Escape);
        tryCompare(menu, "visible", false);
        tryCompare(first, "visible", false);
        tryCompare(deeper, "visible", false);
        tryCompare(page.field, "activeFocus", true);
        note("Escape");
        compare(page.closes, 1);
        page.visible = false;
        return notes;
    }

    function test_inAFocusScope_data(): var {
        return levels();
    }

    // An anchor in a page with a focus scope of its own, such as one of a StackView:
    // forceActiveFocus() out of a popup tells the item of the page of a loss for a moment (Qt
    // 6.11.3: qquickitem.cpp, forceActiveFocus())
    function test_inAFocusScope(data: var) {
        needKeys();
        const expected = walk(testCase, data.variant);
        const scope = createTemporaryObject(focusScope, testCase) as FocusScope;
        compare(walk(scope, data.variant), expected);
    }

    // Away from an entry and back while its submenu fades: the entries of that stay as they are
    function test_backToAFadingSubmenu() {
        const menu = openTwo(Theme.Material3Expressive);
        const first = subOf(menu, 1);
        hover(menu.itemAt(1));
        tryCompare(first, "opened", true);
        const content = first.itemAt(0).contentItem;
        verify(content !== null);
        hover(menu.itemAt(0));
        tryCompare(first, "closing", true);
        hover(menu.itemAt(1));
        tryCompare(first, "closing", false);
        tryCompare(first, "opened", true);
        verify(first.itemAt(0).contentItem === content);
        compare(first.currentIndex, -1);
        menu.dismiss();
        tryCompare(first, "visible", false);
    }

    // The same one level below: the third menu lies in the theme of the second
    function test_backToAFadingSubmenuWithAnother() {
        const menu = openTwo(Theme.Material3Expressive);
        const first = subOf(menu, 1);
        const deeper = subOf(first, 1);
        hover(menu.itemAt(1));
        tryCompare(first, "opened", true);
        hover(first.itemAt(1));
        tryCompare(deeper, "opened", true);
        const content = deeper.itemAt(0).contentItem;
        verify(content !== null);
        hover(first.itemAt(0));
        tryCompare(deeper, "visible", false);
        hover(menu.itemAt(0));
        tryCompare(first, "closing", true);
        hover(menu.itemAt(1));
        tryCompare(first, "opened", true);
        verify(deeper.itemAt(0).contentItem === content);
        menu.dismiss();
        tryCompare(first, "visible", false);
    }

    // Left gives the keys back at once, and a submenu that opens again while it fades does not take
    // them from the menu the next time it closes
    function test_backToASubmenuLeftByKey() {
        const menu = openTwo(Theme.Material3Expressive);
        needKeys();
        const first = subOf(menu, 1);
        const deeper = subOf(first, 1);
        keyClick(Qt.Key_Down);
        keyClick(Qt.Key_Down);
        skipIfActivationLost();
        tryCompare(first, "opened", true);
        keyClick(Qt.Key_Right);
        keyClick(Qt.Key_Down);
        tryCompare(deeper, "opened", true);
        keyClick(Qt.Key_Right);
        compare(deeper.itemAt(0).activeFocus, true);
        keyClick(Qt.Key_Left);
        const atOnce = first.itemAt(1).activeFocus;
        hover(first.itemAt(1));
        tryCompare(deeper, "closing", false);
        tryCompare(deeper, "opened", true);
        compare(first.itemAt(1).activeFocus, true);
        keyClick(Qt.Key_Up);
        compare(first.currentIndex, 0);
        tryCompare(deeper, "visible", false);
        compare(first.itemAt(0).activeFocus, true);
        compare(atOnce, true);
        menu.dismiss();
        tryCompare(first, "visible", false);
    }

    // The overlay of a focus that comes with a mouse has the opacity of that, and keeps it
    // (menu_defaults_m3.g.dart:138-151, ink_well.dart:1070-1095)
    function test_theOverlayOfTheFocus() {
        const scene = createScene({});
        needKeys();
        keyClick(Qt.Key_Shift);
        openSettled(scene);
        const ink = scene.first.background as MenuPanelInk;
        hover(scene.first);
        tryCompare(ink, "focusShown", true);
        compare(ink.focusOpacity, 0.08);
        mouseMove(testCase, 630, 470);
        compare(ink.focusShown, true);
        compare(ink.focusOpacity, 0.08);
        keyClick(Qt.Key_Down);
        const next = scene.check.background as MenuPanelInk;
        compare(next.focusShown, true);
        compare(next.focusOpacity, 0.1);
        keyClick(Qt.Key_Up);
        compare(ink.focusShown, true);
        compare(ink.focusOpacity, 0.1);
    }

    // menu_anchor.dart:3494-3496
    function test_aboveTheKeyboard() {
        const scene = createScene({});
        openSettled(scene);
        ViewInsets.bottom = 200;
        try {
            waitForRendering(testCase);
            const menu = box(scene.menu.background);
            verify(menu.y + menu.height <= 280 + 0.01);
            compare(menu.height, 280 - 16);
        } finally {
            ViewInsets.bottom = undefined;
        }
    }

    // Also where Qt keeps the popup itself at the edge of the window
    function test_theMenuGoesWithItsAnchor() {
        const page = createTemporaryObject(scrolledAnchor, testCase);
        const anchor = page["anchor"] as MenuAnchor;
        const menu = page["menu"] as Menu;
        waitForRendering(testCase);
        anchor.open();
        tryCompare(menu, "opened", true);
        // two entries of 48 and 16: no room below, so above
        fuzzyCompare(box(menu.background).y, 400 - 112, 0.01);
        page["contentY"] = 5;
        fuzzyCompare(box(menu.background).y, 395 - 112, 0.01);
        page["contentY"] = 100;
        fuzzyCompare(box(menu.background).y, 340, 0.01);
        anchor.close();
    }

    // menu_anchor.dart:3944-3956
    function test_aWiderDensity() {
        const scene = createScene({});
        const density = scene.Theme.visualDensity;
        density.horizontal = 2;
        scene.Theme.visualDensity = density;
        openSettled(scene);
        compare(scene.Theme.visualDensity.baseSizeAdjustment.x, 8);
        fuzzyCompare(box(scene.menu.background).x, 48, 0.01);
        fuzzyCompare(box(scene.first).x, 56, 0.01);
    }

    // A menu that an anchor lets go is a popup menu again
    function test_aMenuWithoutItsAnchor() {
        const scene = createScene({});
        const menu = scene.menu;
        openSettled(scene);
        compare(menu.modal, false);
        scene.anchor.close();
        tryCompare(menu, "visible", false);
        scene.anchor.menu = null;
        compare(menu.anchored, false);
        menu.popup(scene, 40, 40);
        tryCompare(menu, "opened", true);
        compare(menu.modal, true);
        menu.close();
        tryCompare(menu, "visible", false);
    }

    function anotherAnchor(scene: Item, x: real): MenuAnchor {
        return createTemporaryQmlObject("import QtQuick; import Material3; MenuAnchor { x: " + x + "; y: 200; Item { width: 80; height: 40 } }", scene) as MenuAnchor;
    }

    function test_aMenuHandedOver_data(): var {
        return [
            {
                tag: "taken before it is let go",
                takenFirst: true
            },
            {
                tag: "let go before it is taken",
                takenFirst: false
            }
        ];
    }

    // It is the menu of the anchor that has it, whichever hears of it first
    function test_aMenuHandedOver(data: var) {
        const scene = createScene({});
        const menu = createTemporaryObject(twoSubmenus, scene) as Menu;
        const former = anotherAnchor(scene, 100);
        const next = anotherAnchor(scene, 300);
        former.menu = menu;
        compare(menu.anchorItem, former);
        if (data.takenFirst)
            next.menu = menu;
        former.menu = null;
        if (!data.takenFirst)
            next.menu = menu;
        compare(menu.anchorItem, next);
        compare(menu.anchored, true);
        next.open();
        tryCompare(menu, "opened", true);
        compare(menu.modal, false);
        next.consumeOutsideTap = true;
        compare(menu.modal, true);
        next.close();
        tryCompare(menu, "visible", false);
        next.menu = null;
        compare(menu.anchorItem, null);
        compare(menu.anchored, false);
    }

    // The menu closes with its anchor and is a popup menu after that
    function test_anAnchorGoesWhileItsMenuIsOpen() {
        const scene = createScene({});
        const menu = createTemporaryObject(twoSubmenus, scene) as Menu;
        const anchor = anotherAnchor(scene, 200);
        anchor.menu = menu;
        anchor.openAt(10, 10);
        tryCompare(menu, "opened", true);
        anchor.destroy();
        tryCompare(menu, "visible", false);
        tryCompare(menu, "anchored", false);
        compare(menu.closing, false);
        compare(menu.atPoint, false);
        menu.popup(scene, 40, 40);
        tryCompare(menu, "opened", true);
        compare(menu.modal, true);
        compare(menu.itemAt(0).height, 48);
        menu.close();
        tryCompare(menu, "visible", false);
    }

    // An anchor that goes before its menu lets it go too
    function test_aMenuOutlivesItsAnchor() {
        const scene = createScene({});
        const menu = createTemporaryObject(twoSubmenus, scene) as Menu;
        const anchor = createTemporaryQmlObject("import QtQuick; import Material3; MenuAnchor { x: 200; y: 200; Item { width: 80; height: 40 } }", scene) as MenuAnchor;
        anchor.menu = menu;
        anchor.openAt(10, 10);
        tryCompare(menu, "opened", true);
        anchor.close();
        tryCompare(menu, "visible", false);
        anchor.destroy();
        tryCompare(menu, "anchored", false);
        compare(menu.atPoint, false);
        menu.popup(scene, 40, 40);
        tryCompare(menu, "opened", true);
        compare(menu.modal, true);
        compare(menu.itemAt(0).height, 48);
        compare(menu.itemAt(0).leftPadding, 12);
        menu.close();
        tryCompare(menu, "visible", false);
    }

    function test_theKeys_data(): var {
        return [
            {
                tag: "left to right",
                mirrored: false,
                into: Qt.Key_Right,
                back: Qt.Key_Left
            },
            {
                tag: "right to left",
                mirrored: true,
                into: Qt.Key_Left,
                back: Qt.Key_Right
            }
        ];
    }

    function test_theKeys(data: var) {
        const scene = createScene({});
        needKeys();
        const overlay = scene.T.Overlay.overlay;
        overlay.LayoutMirroring.enabled = data.mirrored;
        overlay.LayoutMirroring.childrenInherit = data.mirrored;
        scene.anchor.x = 240;
        scene.button.forceActiveFocus();
        openSettled(scene);
        for (let i = 0; i < 5; ++i)
            keyClick(Qt.Key_Down);
        skipIfActivationLost();
        const entry = entryOf(scene.sub);
        compare(scene.menu.currentIndex, 4);
        compare(entry.highlighted, true);
        // opened by the entry's becoming the current one; the keys stay with the entry
        tryCompare(scene.sub, "visible", true);
        compare(entry.activeFocus, true);
        keyClick(data.into);
        compare(scene.subFirst.activeFocus, true);
        keyClick(data.back);
        tryCompare(scene.sub, "visible", false);
        tryCompare(entry, "activeFocus", true);
        compare(scene.menu.visible, true);
        // into the submenu of the submenu, and Escape closes all three
        keyClick(data.into);
        tryCompare(scene.sub, "visible", true);
        keyClick(Qt.Key_Down);
        tryCompare(scene.subSub, "visible", true);
        keyClick(data.into);
        compare(scene.deep.activeFocus, true);
        keyClick(Qt.Key_Escape);
        tryCompare(scene.subSub, "visible", false);
        tryCompare(scene.sub, "visible", false);
        tryCompare(scene.menu, "visible", false);
        tryCompare(scene.button, "activeFocus", true);
        overlay.LayoutMirroring.enabled = false;
        overlay.LayoutMirroring.childrenInherit = false;
    }

    function test_escapeOnTheEntryOfAnOpenSubmenu() {
        const scene = createScene({});
        needKeys();
        openSettled(scene);
        scene.menu.currentIndex = 4;
        tryCompare(scene.sub, "visible", true);
        keyClick(Qt.Key_Escape);
        skipIfActivationLost();
        tryCompare(scene.menu, "visible", false);
        tryCompare(scene.sub, "visible", false);
    }

    function test_aPressBesideIt_data(): var {
        return [
            {
                tag: "reaches what is there",
                consume: false
            },
            {
                tag: "is taken",
                consume: true
            }
        ];
    }

    function test_aPressBesideIt(data: var) {
        const scene = createScene({});
        scene.anchor.consumeOutsideTap = data.consume;
        openSettled(scene);
        hover(entryOf(scene.sub));
        tryCompare(scene.sub, "visible", true);
        mouseClick(testCase, 600, 20);
        skipIfActivationLost();
        tryCompare(scene.menu, "visible", false);
        tryCompare(scene.sub, "visible", false);
        compare(scene.belowPresses, data.consume ? 0 : 1);
    }

    function test_theAnchorTogglesIt() {
        const scene = createScene({});
        mouseClick(scene.button);
        skipIfActivationLost();
        tryCompare(scene.menu, "opened", true);
        mouseClick(scene.button);
        tryCompare(scene.menu, "visible", false);
        wait(50);
        compare(scene.menu.visible, false);
    }

    function test_noEntriesNoMenu() {
        const anchor = createTemporaryQmlObject("import QtQuick; import QtQuick.Controls; import Material3; MenuAnchor { menu: Menu {} }", testCase) as MenuAnchor;
        anchor.open();
        compare(anchor.isOpen, false);
    }

    // The entries of a popup menu keep their form, and one with a submenu has an arrow more
    function test_theSubmenuOfAPopupMenu() {
        const scene = createScene({
            platform: Theme.MacOS
        });
        scene.plainMenu.popup(scene, 40, 40);
        tryCompare(scene.plainMenu, "opened", true);
        waitForRendering(testCase);
        compare(scene.plainMenu.modal, true);
        const plain = scene.plainMenu.itemAt(0) as MenuItem;
        compare(plain.height, 48);
        compare(plain.leftPadding, 12);
        const entry = entryOf(scene.plainSub);
        verify(entry.arrowItem !== null);
        compare(entry.height, 48);
        hover(entry);
        tryCompare(scene.plainSub, "visible", true);
        compare(scene.plainSub.modal, false);
        fuzzyCompare(box(scene.plainSub.background).x, box(entry).x + box(entry).width, 0.01);
        fuzzyCompare(box(scene.plainSub.itemAt(0)).y, box(entry).y, 0.01);
        compare(scene.plainSub.itemAt(0).height, 48);
        scene.plainMenu.dismiss();
        tryCompare(scene.plainSub, "visible", false);
        tryCompare(scene.plainMenu, "visible", false);
    }

    function test_aLongSubmenuScrolls() {
        const scene = createScene({});
        for (let i = 0; i < 20; ++i)
            scene.sub.addAction(createTemporaryQmlObject("import QtQuick.Controls; Action { text: 'More' }", scene) as Action);
        openSettled(scene);
        scene.menu.currentIndex = 4;
        tryCompare(scene.sub, "opened", true);
        waitForRendering(testCase);
        const sub = box(scene.sub.background);
        compare(sub.height, 480 - 16);
        verify(sub.y >= 0 && sub.y + sub.height <= 480);
        const list = scene.sub.contentItem as ListView;
        verify(list.contentHeight > list.height);
        compare(list.height, 480 - 16 - 16);
    }

    // menu_anchor.dart:500-503, 762, 3483-3487
    function test_reservedPadding_data(): var {
        return [
            {
                tag: "by default",
                padding: undefined,
                less: 16
            },
            {
                tag: "none",
                padding: 0,
                less: 0
            },
            {
                tag: "20",
                padding: 20,
                less: 40
            }
        ];
    }

    function test_reservedPadding(data: var) {
        const scene = createScene({});
        compare(scene.menu.reservedPadding, 8);
        if (data.padding !== undefined)
            scene.menu.reservedPadding = data.padding;
        let text = "";
        for (let i = 0; i < 40; ++i)
            text += "A long line ";
        for (let i = 0; i < 20; ++i)
            scene.menu.addAction(createTemporaryQmlObject(`import QtQuick.Controls; Action { text: "${text}" }`, scene) as Action);
        openSettled(scene);
        const menu = box(scene.menu.background);
        compare(menu.width, 640 - data.less);
        compare(menu.height, 480 - data.less);
        // it goes to the edges all the same
        compare(menu.x + menu.width, 640);
        compare(menu.y + menu.height, 480);
    }

    // menu_anchor.dart:1098-1104, 1376-1377
    function test_closeOnActivate_data(): var {
        const rows = [];
        for (const stays of [false, true]) {
            for (const where of ["the menu", "a submenu"]) {
                for (const way of ["mouse", "finger", "key"])
                    rows.push({
                        tag: `${way}, ${where}, ${stays ? "stays" : "closes"}`,
                        stays: stays,
                        sub: where === "a submenu",
                        way: way
                    });
            }
        }
        return rows;
    }

    function test_closeOnActivate(data: var) {
        if (data.way === "key")
            needKeys();
        const scene = createScene({});
        const menu = data.sub ? scene.sub : scene.menu;
        const entry = data.sub ? scene.subFirst : scene.first;
        compare(entry.closeOnActivate, true);
        entry.closeOnActivate = !data.stays;
        openSettled(scene);
        if (data.sub) {
            mouseClick(entryOf(scene.sub));
            tryCompare(scene.sub, "opened", true);
            waitForRendering(testCase);
        }
        for (let times = 1; times <= (data.stays ? 2 : 1); ++times) {
            if (data.way === "mouse") {
                mouseClick(entry);
            } else if (data.way === "finger") {
                tap(entry, 20, 20);
            } else {
                menu.currentIndex = 0;
                keyClick(Qt.Key_Return);
            }
            skipIfActivationLost();
            compare(scene.chosen, times);
        }
        if (!data.stays) {
            tryCompare(scene.menu, "visible", false);
            compare(menu.visible, false);
            return;
        }
        wait(50);
        compare(scene.menu.opened, true);
        compare(menu.opened, true);
        // and closes again once it is to
        entry.closeOnActivate = true;
        mouseClick(entry);
        skipIfActivationLost();
        compare(scene.chosen, 3);
        tryCompare(scene.menu, "visible", false);
    }

    // An entry that an app adds, and one that goes from a menu into another
    function test_closeOnActivateOfAnAddedEntry() {
        const scene = createScene({});
        const added = createTemporaryQmlObject("import Material3; MenuItem { text: 'Added'; closeOnActivate: false }", scene) as MenuItem;
        scene.menu.addItem(added);
        openSettled(scene);
        mouseClick(added);
        skipIfActivationLost();
        compare(scene.menu.visible, true);
        scene.anchor.close();
        tryCompare(scene.menu, "visible", false);
        scene.menu.takeItem(scene.menu.count - 1);
        scene.plainMenu.addItem(added);
        scene.plainMenu.popup(scene, 40, 40);
        tryCompare(scene.plainMenu, "opened", true);
        waitForRendering(testCase);
        mouseClick(added);
        skipIfActivationLost();
        wait(50);
        compare(scene.plainMenu.opened, true);
        scene.plainMenu.dismiss();
        tryCompare(scene.plainMenu, "visible", false);
    }

    // A binding that follows the menu changes while the menu takes the entry, before the template
    // connects to it (Qt 6.11.3: qquickmenu.cpp, insertItem())
    function test_closeOnActivateThatFollowsTheMenu() {
        const scene = createScene({});
        scene.menu.title = "Stays";
        const added = createTemporaryQmlObject("import Material3; MenuItem { text: 'Added'; closeOnActivate: menu?.title !== 'Stays' }", scene) as MenuItem;
        compare(added.closeOnActivate, true);
        scene.menu.addItem(added);
        compare(added.closeOnActivate, false);
        openSettled(scene);
        mouseClick(added);
        skipIfActivationLost();
        wait(50);
        compare(scene.menu.opened, true);
        scene.menu.title = "Closes";
        compare(added.closeOnActivate, true);
        mouseClick(added);
        skipIfActivationLost();
        tryCompare(scene.menu, "visible", false);
    }

    // The entry of a submenu opens it whatever it says
    function test_closeOnActivateOfASubmenusEntry() {
        const scene = createScene({});
        entryOf(scene.sub).closeOnActivate = false;
        openSettled(scene);
        mouseClick(entryOf(scene.sub));
        skipIfActivationLost();
        tryCompare(scene.sub, "opened", true);
        compare(scene.sub.currentIndex, 0);
        compare(scene.menu.visible, true);
    }

    // A finger and a wheel scroll it, a mouse with its button down does not (flutter 3.47.9:
    // widgets/scroll_configuration.dart:29-38, 120); a touchpad is in tst_menuscroll.cpp
    function test_whatScrollsALongSubmenu() {
        const scene = createScene({});
        for (let i = 0; i < 20; ++i)
            scene.sub.addAction(createTemporaryQmlObject("import QtQuick.Controls; Action { text: 'More' }", scene) as Action);
        let chosen = 0;
        for (let i = 0; i < scene.sub.count; ++i)
            (scene.sub.itemAt(i) as MenuItem).triggered.connect(() => ++chosen);
        openSettled(scene);
        scene.menu.currentIndex = 4;
        tryCompare(scene.sub, "opened", true);
        waitForRendering(testCase);
        const list = scene.sub.contentItem as ListView;
        const start = list.contentY;
        const x = box(scene.sub.background).x + 40;
        mousePress(testCase, x, 400);
        for (let y = 390; y >= 250; y -= 10)
            mouseMove(testCase, x, y, 8);
        compare(list.contentY, start);
        mouseRelease(testCase, x, 250);
        wait(50);
        compare(list.contentY, start);
        compare(chosen, 0);
        compare(scene.sub.opened, true);

        mouseWheel(testCase, x, 250, 0, -120);
        tryVerify(() => list.contentY > start);
        list.cancelFlick();
        list.contentY = start;

        const touch = touchEvent(testCase);
        touch.press(0, testCase, x, 400).commit();
        for (let y = 390; y >= 250; y -= 10) {
            wait(8);
            touch.move(0, testCase, x, y).commit();
        }
        tryVerify(() => list.contentY > start + 50);
        touch.release(0, testCase, x, 250).commit();
        compare(chosen, 0);
        compare(scene.sub.opened, true);
        scene.menu.dismiss();
        tryCompare(scene.sub, "visible", false);
    }

    function test_theMenuGoesAsItsSubmenuOpens_data(): var {
        return [
            {
                tag: "a menu in a Loader",
                component: twoSubmenus
            },
            {
                tag: "a page in a Loader",
                component: pageOfAMenu
            }
        ];
    }

    // An entry opens its submenu a moment after it becomes the current one, and the menu may be on
    // its way out by then: its context has ended and it is deleted later. The menu of a page has
    // lost its window with the page and is not visible; one that the Loader holds itself is.
    function test_theMenuGoesAsItsSubmenuOpens(data: var) {
        failOnWarning(/Internal error|Exception occurred|not a function/);
        const scene = createScene({});
        const loader = createTemporaryObject(emptyLoader, scene) as Loader;
        loader.sourceComponent = data.component;
        const menu = ((loader.item as Menu) ?? loader.item.menu) as Menu;
        menu.popup(40, 40);
        tryCompare(menu, "opened", true);
        waitForRendering(testCase);
        let gone = false;
        menu.Component.destruction.connect(() => gone = true);
        menu.currentIndex = 1;
        compare((menu.itemAt(1) as MenuItem).highlighted, true);
        compare(subOf(menu, 1).visible, false);
        loader.active = false;
        compare(gone, true);
        wait(50);
    }

    function test_entriesBeforeTheOthersAtOpening() {
        const scene = createScene({});
        const insert = () => {
            const item = createTemporaryQmlObject("import Material3; import QtQuick.Controls; MenuItem { text: 'New' }", scene) as MenuItem;
            scene.sub.insertItem(0, item);
        };
        scene.sub.aboutToShow.connect(insert);
        openSettled(scene);
        scene.menu.currentIndex = 4;
        tryCompare(scene.sub, "opened", true);
        waitForRendering(testCase);
        compare(scene.sub.count, 3);
        fuzzyCompare(box(scene.sub.itemAt(0)).y, box(entryOf(scene.sub)).y, 0.01);
        scene.sub.aboutToShow.disconnect(insert);
    }

    function test_expressive() {
        const scene = createScene({
            variant: Theme.Material3Expressive
        });
        openSettled(scene);
        const entry = entryOf(scene.sub);
        compare(entry.panelled, false);
        compare((entry.trailingIconItem as Icon).name, "arrow_right");
        compare(entry.trailingIconItem.width, 20);
        hover(entry);
        tryCompare(scene.sub, "opened", true);
        tryCompare(scene.sub, "motionTime", 1);
        waitForRendering(testCase);
        const parent = box(entry);
        fuzzyCompare(box(scene.sub.itemAt(0)).y, parent.y, 0.5);
        scene.anchor.close();
        tryCompare(scene.sub, "visible", false);
        tryCompare(scene.menu, "visible", false);
    }

    // Each menu says for itself whether its groups are set apart, and a menu that changes it keeps
    // its open submenu beside its entry
    function test_groupsAndSubmenus() {
        const scene = createScene({});
        const menu = createTemporaryObject(groupedMenu, scene.anchor) as Menu;
        scene.anchor.menu = menu;
        scene.anchor.open();
        tryCompare(menu, "opened", true);
        // two entries, the edge between the groups, and the entry of the submenu
        compare(menu.count, 4);
        menu.currentIndex = 3;
        const entry = menu.itemAt(3) as MenuItem;
        const sub = entry.subMenu as Menu;
        tryCompare(sub, "opened", true);
        compare(sub.count, 3);
        compare(sub.grouped, true);
        waitForRendering(testCase);
        const before = box(entry).y;
        menu.grouped = false;
        tryCompare(menu, "count", 3);
        waitForRendering(testCase);
        verify(box(entry).y < before);
        compare(sub.visible, true);
        compare(sub.grouped, true);
        compare(sub.count, 3);
        fuzzyCompare(box(sub.itemAt(0)).y, box(entry).y, 0.01);
        menu.dismiss();
        tryCompare(menu, "visible", false);
        scene.anchor.menu = null;
    }

    // An entry with a submenu that is moved by scrolling
    function test_theSubmenuFollowsItsEntry() {
        const scene = createScene({});
        const menu = createTemporaryObject(groupedMenu, scene.anchor) as Menu;
        scene.anchor.menu = menu;
        for (let i = 0; i < 12; ++i)
            menu.addAction(createTemporaryQmlObject("import QtQuick.Controls; Action { text: 'More' }", menu) as Action);
        scene.anchor.open();
        tryCompare(menu, "opened", true);
        menu.currentIndex = 3;
        const entry = menu.itemAt(3) as MenuItem;
        const sub = entry.subMenu as Menu;
        tryCompare(sub, "opened", true);
        const list = menu.contentItem as ListView;
        list.contentY += 30;
        waitForRendering(testCase);
        fuzzyCompare(box(sub.itemAt(0)).y, box(entry).y, 0.01);
        menu.dismiss();
        scene.anchor.menu = null;
    }
}
