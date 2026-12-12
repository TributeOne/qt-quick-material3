// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Templates as T
import QtTest
import Material3
import "../pixels.js" as Pixels

// The barrier of the style's Menu: what the source's route does with its ModalBarrier
// (popup_menu.dart:1018, 1021; flutter: widgets/modal_barrier.dart). A press beside the
// open menu closes it when it is released and reaches nothing below; what lies below is
// not hovered and not scrolled; nothing is drawn for it. Each with a mouse and with a
// touch point, and with a control, a MouseArea and a TapHandler below.
//
// While the menu closes it takes no pointer, neither beside it nor on its surface, as the
// source's route ignores pointers while it runs backwards (flutter: widgets/routes.dart:
// 1223-1225, 2281-2284, read at 3.41.7): a click right after closing arrives below. The
// same on the test's own clock is in tst_menuanimation.cpp.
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

    component TestScene: Item {
        id: sceneRoot

        property alias opener: openerButton
        property alias tapOpener: tapOpenerItem
        property alias menu: sceneMenu
        property alias button: belowButton
        property alias area: belowArea
        property alias underMenu: underMenuArea
        property alias tapped: belowTapped
        property alias flickable: belowFlickable
        property alias dialog: sceneDialog
        property alias dialogOpener: dialogButton
        property alias dialogMenu: menuInDialog
        property alias tintedDialog: dialogWithOverlay
        property alias red: redOverlay

        property int triggered: 0
        property int openerClicks: 0
        property int tapOpenerTaps: 0
        property int dialogMenuTriggered: 0
        readonly property Item root: sceneRoot.Window.contentItem

        anchors.fill: parent

        Rectangle {
            anchors.fill: parent
            color: "white"
        }

        // opens its menu below itself, as an app does
        Button {
            id: openerButton

            x: 16
            y: 16
            width: 80
            height: 40
            text: "Open"
            onClicked: {
                ++sceneRoot.openerClicks;
                sceneMenu.popup(openerButton, 0, openerButton.height);
            }
        }

        Rectangle {
            id: tapOpenerItem

            x: 16
            y: 300
            width: 80
            height: 40
            color: "#dddddd"

            TapHandler {
                onTapped: {
                    ++sceneRoot.tapOpenerTaps;
                    sceneMenu.popup(tapOpenerItem, 0, -200);
                }
            }
        }

        Button {
            id: belowButton

            property int presses: 0
            property int clicks: 0

            x: 220
            y: 16
            width: 100
            height: 40
            hoverEnabled: true
            text: "Below"
            onPressed: ++presses
            onClicked: ++clicks
        }

        MouseArea {
            id: belowArea

            property int presses: 0
            property int clicks: 0

            x: 220
            y: 76
            width: 100
            height: 40
            hoverEnabled: true
            onPressed: ++presses
            onClicked: ++clicks
        }

        Rectangle {
            id: belowTapped

            property int presses: 0
            property int taps: 0
            readonly property bool hovered: hover.hovered

            x: 220
            y: 136
            width: 100
            height: 40
            color: "#eeeeee"

            TapHandler {
                onPressedChanged: {
                    if (pressed)
                        ++belowTapped.presses;
                }
                onTapped: ++belowTapped.taps
            }

            HoverHandler {
                id: hover
            }
        }

        // where the second entry of the open menu lies (16, 120, 112 x 48)
        MouseArea {
            id: underMenuArea

            property int presses: 0
            property int clicks: 0

            x: 20
            y: 124
            width: 100
            height: 40
            hoverEnabled: true
            onPressed: ++presses
            onClicked: ++clicks
        }

        Flickable {
            id: belowFlickable

            x: 220
            y: 196
            width: 100
            height: 100
            contentHeight: 1000
            clip: true

            Rectangle {
                width: 100
                height: 1000
                color: "#ccddee"
            }
        }

        Menu {
            id: sceneMenu

            Theme.brightness: Theme.Light

            MenuItem {
                text: "Item 1"
                onTriggered: ++sceneRoot.triggered
            }

            MenuItem {
                text: "Item 2"
                onTriggered: ++sceneRoot.triggered
            }
        }

        // Qt's own dialog: the style has none yet
        Dialog {
            id: sceneDialog

            x: 100
            y: 100
            width: 200
            height: 200
            modal: true
            closePolicy: Popup.NoAutoClose

            Button {
                id: dialogButton

                property int clicks: 0

                x: 0
                y: 0
                width: 80
                height: 40
                text: "Menu"
                onClicked: {
                    ++clicks;
                    menuInDialog.popup(dialogButton, 0, dialogButton.height);
                }
            }

            Menu {
                id: menuInDialog

                Theme.brightness: Theme.Light

                MenuItem {
                    text: "In the dialog"
                    onTriggered: ++sceneRoot.dialogMenuTriggered
                }
            }
        }

        // a dialog of an app that dims what is below it in its own way
        Dialog {
            id: dialogWithOverlay

            x: 150
            y: 250
            width: 100
            height: 100
            modal: true
            closePolicy: Popup.NoAutoClose

            Overlay.modal: Rectangle {
                color: "#ff0000"
            }
        }

        Component {
            id: redOverlay

            Rectangle {
                color: "#ff0000"
            }
        }
    }

    function createScene(): TestScene {
        const scene = createTemporaryObject(sceneComponent, testCase) as TestScene;
        verify(scene);
        waitForRendering(scene);
        return scene;
    }

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
        mouseMove(testCase, 395, 395);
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

    function press(scene: TestScene, touch: bool, x: real, y: real) {
        if (touch)
            touchEvent(scene.root).press(0, scene.root, x, y).commit();
        else
            mousePress(scene.root, x, y);
        testCase.skipIfActivationLost();
    }

    function move(scene: TestScene, touch: bool, x: real, y: real) {
        if (touch)
            touchEvent(scene.root).move(0, scene.root, x, y).commit();
        else
            mouseMove(scene.root, x, y);
        testCase.skipIfActivationLost();
    }

    function release(scene: TestScene, touch: bool, x: real, y: real) {
        if (touch)
            touchEvent(scene.root).release(0, scene.root, x, y).commit();
        else
            mouseRelease(scene.root, x, y);
        testCase.skipIfActivationLost();
    }

    function click(scene: TestScene, touch: bool, x: real, y: real) {
        press(scene, touch, x, y);
        release(scene, touch, x, y);
    }

    function openMenu(scene: TestScene) {
        scene.menu.popup(scene.opener, 0, scene.opener.height);
        tryCompare(scene.menu, "opened", true);
        // below the opener: 16, 56, 112 x 112
        compare(scene.menu.background.mapToItem(scene.root, 0, 0), Qt.point(16, 56));
    }

    // (a) press and release beside the open menu: it closes on the release, and what is
    // below gets neither the press nor a click or tap
    function test_clickBesideIsSwallowed_data(): var {
        return pointers();
    }

    function test_clickBesideIsSwallowed(data: var) {
        const scene = createScene();
        const targets = [
            {
                item: scene.button,
                done: "clicks",
                y: 36
            },
            {
                item: scene.area,
                done: "clicks",
                y: 96
            },
            {
                item: scene.tapped,
                done: "taps",
                y: 156
            }
        ];
        for (const target of targets) {
            openMenu(scene);
            press(scene, data.touch, 270, target.y);
            // not on the press (the source dismisses on tap up)
            compare(scene.menu.opened, true);
            compare(target.item.presses, 0);
            release(scene, data.touch, 270, target.y);
            compare(scene.menu.opened, false);
            compare(target.item.presses, 0);
            compare(target.item[target.done], 0);
            tryCompare(scene.menu, "visible", false);
            compare(target.item.presses, 0);
            compare(target.item[target.done], 0);
            compare(scene.triggered, 0);

            // closed, the same click arrives
            click(scene, data.touch, 270, target.y);
            compare(target.item.presses, 1);
            tryCompare(target.item, target.done, 1);
        }
    }

    // (b) the same on what opened the menu: it closes and does not open again
    function test_clickOnTheOpenerClosesOnly_data(): var {
        return pointers();
    }

    function test_clickOnTheOpenerClosesOnly(data: var) {
        const scene = createScene();
        // a control as the opener
        click(scene, data.touch, 56, 36);
        compare(scene.openerClicks, 1);
        tryCompare(scene.menu, "opened", true);
        click(scene, data.touch, 56, 36);
        compare(scene.menu.opened, false);
        tryCompare(scene.menu, "visible", false);
        wait(50);
        compare(scene.menu.visible, false);
        compare(scene.openerClicks, 1);
        // and a third click opens it again
        click(scene, data.touch, 56, 36);
        compare(scene.openerClicks, 2);
        tryCompare(scene.menu, "opened", true);
        scene.menu.close();
        tryCompare(scene.menu, "visible", false);

        // a TapHandler as the opener; its menu opens above it
        click(scene, data.touch, 56, 320);
        tryCompare(scene, "tapOpenerTaps", 1);
        tryCompare(scene.menu, "opened", true);
        click(scene, data.touch, 56, 320);
        compare(scene.menu.opened, false);
        tryCompare(scene.menu, "visible", false);
        wait(50);
        compare(scene.menu.visible, false);
        compare(scene.tapOpenerTaps, 1);
    }

    // (c) while the menu is open nothing below is hovered, and the menu's entries are
    function test_nothingBelowIsHovered() {
        const scene = createScene();
        openMenu(scene);
        const first = scene.menu.itemAt(0) as MenuItem;

        mouseMove(scene.root, 269, 36);
        mouseMove(scene.root, 270, 36);
        wait(20);
        compare(scene.button.hovered, false);
        mouseMove(scene.root, 269, 96);
        mouseMove(scene.root, 270, 96);
        wait(20);
        compare(scene.area.containsMouse, false);
        mouseMove(scene.root, 269, 156);
        mouseMove(scene.root, 270, 156);
        wait(20);
        compare(scene.tapped.hovered, false);
        // the opener, which the menu does not cover
        mouseMove(scene.root, 55, 36);
        mouseMove(scene.root, 56, 36);
        wait(20);
        compare(scene.opener.hovered, false);

        mouseMove(scene.root, 71, 88);
        mouseMove(scene.root, 72, 88);
        tryCompare(first, "hovered", true);
        compare(scene.menu.currentIndex, 0);
        compare(scene.button.hovered, false);
        compare(scene.area.containsMouse, false);
        compare(scene.tapped.hovered, false);

        // While the menu closes, what is below is hovered again and the entries are not:
        // the source's route ignores the pointer then, its barrier and its content
        // (flutter: widgets/routes.dart:1223-1225, 2281-2284), and the source looks again
        // after every frame which region is under the mouse (flutter:
        // rendering/binding.dart:494-513). The menu closes for 300 ms; the moves take
        // far less.
        scene.menu.close();
        mouseMove(scene.root, 71, 89);
        // (a check that waits is followed by one that the menu is still there)
        mouseMove(scene.root, 72, 89);
        tryCompare(first, "hovered", false);
        compare(scene.menu.visible, true);
        mouseMove(scene.root, 69, 144);
        mouseMove(scene.root, 70, 144);
        tryCompare(scene.underMenu, "containsMouse", true);
        compare(scene.menu.visible, true);
        mouseMove(scene.root, 269, 36);
        mouseMove(scene.root, 270, 36);
        tryCompare(scene.button, "hovered", true);
        compare(scene.menu.visible, true);
        mouseMove(scene.root, 270, 96);
        tryCompare(scene.area, "containsMouse", true);
        compare(scene.menu.visible, true);
        mouseMove(scene.root, 270, 156);
        tryCompare(scene.tapped, "hovered", true);
        compare(scene.menu.visible, true);
        tryCompare(scene.menu, "visible", false);
    }

    // (d) a wheel over a Flickable below does nothing while the menu is open, and scrolls
    // it again once the menu closes (flutter: widgets/routes.dart:2281-2284)
    function test_wheelBelowIsSwallowed() {
        const scene = createScene();
        // what the wheel does without a menu
        mouseWheel(scene.root, 270, 246, 0, -120);
        tryVerify(() => scene.flickable.contentY > 0, 1000, "the wheel of the test does not scroll at all");
        scene.flickable.cancelFlick();
        scene.flickable.contentY = 0;
        wait(50);

        openMenu(scene);
        mouseWheel(scene.root, 270, 246, 0, -120);
        wait(200);
        compare(scene.flickable.contentY, 0);
        compare(scene.menu.opened, true);
        scene.menu.close();
        mouseWheel(scene.root, 270, 246, 0, -120);
        compare(scene.menu.visible, true);
        // the wheel came while the menu was there; the Flickable scrolls by it
        tryVerify(() => scene.flickable.contentY > 0, 1000, "the wheel does not reach the Flickable while the menu closes");
        tryCompare(scene.menu, "visible", false);
    }

    // (h) A click right after the menu began to close arrives below it: beside the menu
    // and on the place its surface still covers, after close() and after an entry was
    // triggered. The source's route ignores pointers on its barrier and its content while
    // it runs backwards (flutter: widgets/routes.dart:1223-1225, 2281-2284). The menu
    // takes 300 ms to close; the click comes 50 ms after it began.
    function test_clickRightAfterClosingArrives_data(): var {
        return pointers();
    }

    function test_clickRightAfterClosingArrives(data: var) {
        const scene = createScene();
        const targets = [
            {
                item: scene.button,
                done: "clicks",
                x: 270,
                y: 36
            },
            {
                item: scene.area,
                done: "clicks",
                x: 270,
                y: 96
            },
            {
                item: scene.tapped,
                done: "taps",
                x: 270,
                y: 156
            },
            {
                // below the second entry
                item: scene.underMenu,
                done: "clicks",
                x: 70,
                y: 144
            }
        ];
        for (const byEntry of [false, true]) {
            for (const target of targets) {
                const presses = target.item.presses;
                const done = target.item[target.done];
                const triggered = scene.triggered;
                openMenu(scene);
                if (byEntry) {
                    click(scene, data.touch, 72, 88);
                    compare(scene.triggered, triggered + 1);
                } else {
                    scene.menu.close();
                }
                compare(scene.menu.opened, false);
                wait(50);
                compare(scene.menu.visible, true);
                click(scene, data.touch, target.x, target.y);
                compare(target.item.presses, presses + 1, (byEntry ? "after an entry, " : "after close(), ") + target.item);
                tryCompare(target.item, target.done, done + 1);
                // no entry was triggered by it
                compare(scene.triggered, triggered + (byEntry ? 1 : 0));
                tryCompare(scene.menu, "visible", false);
            }
        }

        // Opened again while it closes, the menu goes on closing (the template's doing,
        // Qt 6.11.3); opened after that, it takes the pointer again: a click beside it
        // closes it and reaches nothing, a click on an entry triggers it
        openMenu(scene);
        scene.menu.close();
        wait(50);
        scene.menu.popup(scene.opener, 0, scene.opener.height);
        tryCompare(scene.menu, "visible", false);
        openMenu(scene);
        compare(scene.menu.modal, true);
        const clicks = scene.button.clicks;
        click(scene, data.touch, 270, 36);
        compare(scene.button.clicks, clicks);
        compare(scene.menu.opened, false);
        tryCompare(scene.menu, "visible", false);
        openMenu(scene);
        const triggered = scene.triggered;
        const underMenu = scene.underMenu.presses;
        click(scene, data.touch, 70, 144);
        compare(scene.triggered, triggered + 1);
        compare(scene.underMenu.presses, underMenu);
        tryCompare(scene.menu, "visible", false);
    }

    // The pixels of the scene away from the menu and its shadow
    function samples(scene: TestScene): list<color> {
        const image = grabImage(scene.root);
        const colors = [];
        for (const point of [Qt.point(5, 5), Qt.point(200, 8), Qt.point(270, 36), Qt.point(270, 156), Qt.point(270, 246), Qt.point(390, 390), Qt.point(56, 320), Qt.point(180, 380)])
            colors.push(Pixels.at(image, scene.root, point.x, point.y));
        return colors;
    }

    // (e) nothing is drawn for the barrier. What Qt puts below the menu to keep the
    // pointer from what lies there is one empty item.
    function test_nothingIsDrawnForTheBarrier() {
        const scene = createScene();
        const overlay = T.Overlay.overlay;
        const before = samples(scene);
        const childrenBefore = overlay.children.length;

        openMenu(scene);
        compare(scene.menu.modal, true);
        // dim follows modal: with dim: false what is below would be hovered (Qt 6.11.3)
        compare(scene.menu.dim, true);
        compare(overlay.children.length, childrenBefore + 2);
        const popupItem = scene.menu.contentItem.parent;
        let barrier = null;
        for (const child of overlay.children) {
            if (child !== popupItem && child.visible)
                barrier = child;
        }
        verify(barrier);
        // an empty item of the size of the window, below the menu
        compare(barrier.children.length, 0);
        verify(!(barrier instanceof Rectangle));
        compare(barrier.width, 400);
        compare(barrier.height, 400);
        verify(barrier.z <= popupItem.z);
        compare(samples(scene), before);

        scene.menu.close();
        tryCompare(scene.menu, "visible", false);
        tryCompare(overlay.children, "length", childrenBefore);
    }

    // An app's own dimming for its modal popups, on the window and on a dialog, is not
    // the menu's
    function test_appOverlayDoesNotDimTheMenu() {
        const scene = createScene();
        const overlay = T.Overlay.overlay;
        const before = samples(scene);

        overlay.modal = scene.red;
        openMenu(scene);
        compare(samples(scene), before);
        scene.menu.close();
        tryCompare(scene.menu, "visible", false);

        // the app's dialog is dimmed in the app's way; a menu above it adds nothing
        scene.tintedDialog.open();
        tryCompare(scene.tintedDialog, "opened", true);
        const dimmed = samples(scene);
        verify(Qt.colorEqual(dimmed[0], "#ff0000"));
        openMenu(scene);
        compare(samples(scene), dimmed);
        scene.menu.close();
        tryCompare(scene.menu, "visible", false);
        scene.tintedDialog.close();
        tryCompare(scene.tintedDialog, "visible", false);
    }

    function cleanup() {
        const overlay = T.Overlay.overlay;
        if (overlay)
            overlay.modal = null;
    }

    // (f) Escape closes, with and without a current entry
    function test_escapeCloses() {
        // Keys go to the active window. Under the offscreen platform there is no desktop
        // whose focus the test would take, so it activates its window there itself; in a
        // real window it never does.
        const window = testCase.Window.window;
        if (!window.active && Qt.platform.pluginName === "offscreen") {
            window.requestActivate();
            tryCompare(window, "active", true);
        }
        if (!window.active)
            skip("A real window that is not the active one of the desktop: no keys reach it");
        const scene = createScene();
        openMenu(scene);
        compare(scene.menu.currentIndex, -1);
        verify(scene.menu.activeFocus);
        keyClick(Qt.Key_Escape);
        testCase.skipIfActivationLost();
        compare(scene.menu.opened, false);
        tryCompare(scene.menu, "visible", false);

        openMenu(scene);
        keyClick(Qt.Key_Down);
        compare(scene.menu.currentIndex, 0);
        keyClick(Qt.Key_Escape);
        testCase.skipIfActivationLost();
        compare(scene.menu.opened, false);
        tryCompare(scene.menu, "visible", false);
        compare(scene.triggered, 0);
    }

    // (g) a press inside that is released outside neither closes nor triggers; a press
    // outside that is released inside triggers nothing
    function test_pressAndReleaseOnDifferentSides_data(): var {
        return pointers();
    }

    function test_pressAndReleaseOnDifferentSides(data: var) {
        const scene = createScene();
        openMenu(scene);
        const first = scene.menu.itemAt(0) as MenuItem;

        press(scene, data.touch, 72, 88);
        compare(first.down, true);
        move(scene, data.touch, 150, 88);
        move(scene, data.touch, 270, 36);
        release(scene, data.touch, 270, 36);
        compare(first.down, false);
        compare(scene.triggered, 0);
        compare(scene.menu.opened, true);
        compare(scene.button.presses, 0);
        compare(scene.button.clicks, 0);
        wait(50);
        compare(scene.menu.opened, true);

        press(scene, data.touch, 270, 36);
        compare(scene.menu.opened, true);
        move(scene, data.touch, 150, 88);
        move(scene, data.touch, 72, 88);
        release(scene, data.touch, 72, 88);
        compare(scene.triggered, 0);
        compare(scene.button.presses, 0);
        compare(scene.button.clicks, 0);
        // the menu stays open: nothing was released outside
        compare(scene.menu.opened, true);

        // and an ordinary click on the entry still triggers it
        click(scene, data.touch, 72, 88);
        compare(scene.triggered, 1);
        tryCompare(scene.menu, "visible", false);
    }

    // (i) a menu opened from inside a modal dialog lies above it and blocks as elsewhere
    function test_menuInAModalDialog_data(): var {
        return pointers();
    }

    function test_menuInAModalDialog(data: var) {
        const scene = createScene();
        scene.dialog.open();
        tryCompare(scene.dialog, "opened", true);
        const opener = scene.dialogOpener;
        const center = opener.mapToItem(scene.root, opener.width / 2, opener.height / 2);

        click(scene, data.touch, center.x, center.y);
        compare(opener.clicks, 1);
        const menu = scene.dialogMenu;
        tryCompare(menu, "opened", true);
        const popupItem = menu.contentItem.parent;
        const dialogItem = scene.dialog.contentItem.parent;
        // above the dialog
        const children = T.Overlay.overlay.children;
        let menuAt = -1;
        let dialogAt = -1;
        for (let i = 0; i < children.length; ++i) {
            if (children[i] === popupItem)
                menuAt = i;
            if (children[i] === dialogItem)
                dialogAt = i;
        }
        verify(menuAt >= 0 && dialogAt >= 0);
        verify(popupItem.z > dialogItem.z || (popupItem.z === dialogItem.z && menuAt > dialogAt), "menu " + popupItem.z + "/" + menuAt + ", dialog " + dialogItem.z + "/" + dialogAt);

        // a click on the dialog's own button beside the menu: the menu closes, the button
        // is not clicked, the dialog stays
        click(scene, data.touch, center.x, center.y);
        compare(menu.opened, false);
        compare(opener.clicks, 1);
        tryCompare(menu, "visible", false);
        compare(scene.dialog.opened, true);

        // a click outside of both: the menu closes, the dialog stays, nothing below
        click(scene, data.touch, center.x, center.y);
        tryCompare(menu, "opened", true);
        click(scene, data.touch, 270, 36);
        compare(menu.opened, false);
        tryCompare(menu, "visible", false);
        compare(scene.dialog.opened, true);
        compare(scene.button.presses, 0);
        compare(scene.button.clicks, 0);

        // the entry of the menu works above the dialog
        click(scene, data.touch, center.x, center.y);
        tryCompare(menu, "opened", true);
        const entry = menu.itemAt(0);
        const onEntry = entry.mapToItem(scene.root, entry.width / 2, entry.height / 2);
        click(scene, data.touch, onEntry.x, onEntry.y);
        compare(scene.dialogMenuTriggered, 1);
        tryCompare(menu, "visible", false);
        compare(scene.dialog.opened, true);

        // the dialog is still modal
        click(scene, data.touch, 270, 36);
        compare(scene.button.clicks, 0);
        scene.dialog.close();
        tryCompare(scene.dialog, "visible", false);
    }

    // The menu is modal whenever it is open, also right after open() and after it has
    // closed, and whatever transitions an app gives it: whether it closes is the popup's
    // own state, not that of the style's transitions. With the style's transitions, with
    // an app's own enter, and with neither enter nor exit; each closed and opened again.
    function test_modalWhateverTheTransitions_data(): var {
        return [
            {
                tag: "the style's"
            },
            {
                tag: "own enter",
                component: ownEnterMenu
            },
            {
                tag: "no enter, no exit",
                component: noTransitionMenu
            }
        ];
    }

    function test_modalWhateverTheTransitions(data: var) {
        const scene = createScene();
        let menu = scene.menu;
        if (data.component) {
            menu = createTemporaryObject(data.component, scene) as Menu;
            verify(menu);
        }
        // the style's menu of the scene counts on the scene, the others on themselves
        const triggered = () => data.component ? menu["triggeredCount"] : scene.triggered;
        const before = triggered();
        for (let round = 0; round < 2; ++round) {
            compare(menu.modal, true, "closed, round " + round);
            menu.popup(scene.opener, 0, scene.opener.height);
            compare(menu.modal, true, "right after popup(), round " + round);
            tryCompare(menu, "opened", true);
            compare(menu.modal, true);
            // a click beside closes it and reaches nothing
            const clicks = scene.button.clicks;
            click(scene, false, 270, 36);
            compare(scene.button.clicks, clicks);
            compare(menu.opened, false);
            tryCompare(menu, "visible", false);
            compare(menu.modal, true, "closed again, round " + round);
            // an entry is triggered
            menu.popup(scene.opener, 0, scene.opener.height);
            tryCompare(menu, "opened", true);
            const underMenu = scene.underMenu.presses;
            click(scene, false, 70, 144);
            compare(triggered(), before + round + 1);
            compare(scene.underMenu.presses, underMenu);
            tryCompare(menu, "visible", false);
        }
    }

    name: "MenuModal"
    when: windowShown
    width: 400
    height: 400
    visible: true

    // a menu with an app's own opening: a fade of 50 ms
    Component {
        id: ownEnterMenu

        Menu {
            id: ownEnter

            property int triggeredCount: 0

            Theme.brightness: Theme.Light

            enter: Transition {
                NumberAnimation {
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: 50
                }
            }

            MenuItem {
                text: "Item 1"
            }

            MenuItem {
                text: "Item 2"
                onTriggered: ++ownEnter.triggeredCount
            }
        }
    }

    // a menu without transitions
    Component {
        id: noTransitionMenu

        Menu {
            id: noTransition

            property int triggeredCount: 0

            Theme.brightness: Theme.Light

            enter: null
            exit: null

            MenuItem {
                text: "Item 1"
            }

            MenuItem {
                text: "Item 2"
                onTriggered: ++noTransition.triggeredCount
            }
        }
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
