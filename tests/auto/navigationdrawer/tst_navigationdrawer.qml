// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The NavigationDrawer against its source (navigation_drawer.dart;
// generated/navigation_drawer_defaults_m3.g.dart): the list with destinations and other
// children, the header and the footer, the parts of a destination with their places and colors,
// the choice, the keyboard and what assistive technology is told. How it opens is Drawer's
// (tests/auto/drawer), the indicator's moments are in tst_navigationdraweranimation.cpp.
TestCase {
    id: testCase

    name: "NavigationDrawer"
    when: windowShown
    visible: true
    width: 500
    height: 600

    component Menu3: Item {
        id: holder

        property alias drawer: drawer
        property alias songs: songs
        property alias search: search
        property alias settings: settings
        property alias divider: divider
        property alias extra: extra
        property list<int> told: []

        width: 500
        height: 600

        NavigationDrawer {
            id: drawer

            Theme.platform: Theme.Android
            Theme.brightness: Theme.Light
            onDestinationSelected: index => holder.told.push(index)

            NavigationDrawerDestination {
                id: songs

                text: "Songs"
                icon.name: "library_music"
            }

            NavigationDrawerDestination {
                id: search

                text: "Search"
                icon.name: "search"
                selectedIcon: "home"
            }

            Divider {
                id: divider

                width: parent.width
            }

            NavigationDrawerDestination {
                id: settings

                text: "Settings"
                icon.name: "settings"
            }

            Repeater {
                id: extra

                model: 0
                delegate: NavigationDrawerDestination {
                    text: "Extra"
                    icon.name: "star"
                }
            }
        }
    }

    Component {
        id: menuComponent

        Menu3 {}
    }

    Component {
        id: headerComponent

        Rectangle {
            width: 100
            height: 40
        }
    }

    function make(): Menu3 {
        return createTemporaryObject(menuComponent, testCase) as Menu3;
    }

    function openFully(menu: Menu3): void {
        menu.drawer.open();
        tryCompare(menu.drawer, "opened", true);
        tryCompare(menu.drawer, "position", 1);
        waitForRendering(testCase);
    }

    function colorOf(item: Item): color {
        const text = item as Text;
        if (text !== null)
            return text.color;
        const icon = item as Icon;
        return icon !== null ? icon.color : (item as Rectangle).color;
    }

    function placeOf(item: Item): rect {
        const at = item.mapToItem(testCase, 0, 0);
        return Qt.rect(at.x, at.y, item.width, item.height);
    }

    // navigation_drawer.dart:390-423; navigation_drawer_defaults_m3.g.dart:14-16, 39
    function test_layout(): void {
        const menu = make();
        openFully(menu);
        compare(placeOf(menu.songs), Qt.rect(12, 0, 280, 56));
        compare(placeOf(menu.search), Qt.rect(12, 56, 280, 56));
        compare(menu.divider.mapToItem(testCase, 0, 0).y, 112);
        compare(placeOf(menu.settings), Qt.rect(12, 112 + menu.divider.height, 280, 56));
        compare(placeOf(menu.songs.iconItem), Qt.rect(28, 16, 24, 24));
        compare(placeOf(menu.songs.labelItem).x, 64);
        compare(placeOf(menu.songs.labelItem).y, 18);
        compare(menu.songs.labelItem.height, 20);
        compare(placeOf(menu.songs.indicatorItem), Qt.rect(12, 0, 280, 56));
        compare(menu.search.indicatorItem, null);
        // a wide drawer: the indicator is no wider than 336, in the middle of the tile
        menu.drawer.width = 420;
        compare(menu.songs.width, 396);
        compare(placeOf(menu.songs.indicatorItem), Qt.rect(42, 0, 336, 56));
        menu.drawer.tilePadding = 20;
        compare(placeOf(menu.songs).x, 20);
        compare(menu.songs.width, 380);
    }

    function test_mirrored(): void {
        const menu = make();
        menu.LayoutMirroring.enabled = true;
        menu.LayoutMirroring.childrenInherit = true;
        openFully(menu);
        compare(placeOf(menu.songs), Qt.rect(208, 0, 280, 56));
        compare(placeOf(menu.songs.iconItem).x, 488 - 16 - 24);
        const label = placeOf(menu.songs.labelItem);
        compare(label.x + label.width, 488 - 52);
    }

    function test_textScale(): void {
        const menu = make();
        menu.drawer.Theme.textScale = 2;
        openFully(menu);
        compare(menu.songs.height, 56);
        compare(menu.songs.labelItem.height, 40);
        compare(placeOf(menu.songs.labelItem).y, 8);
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

    // navigation_drawer_defaults_m3.g.dart:24-60
    function test_colors(row: var): void {
        const menu = make();
        menu.drawer.Theme.brightness = row.brightness;
        const scheme = menu.drawer.Theme.colorScheme;
        const variant = scheme.onSurfaceVariant;
        const disabled = Qt.rgba(variant.r, variant.g, variant.b, 0.38);
        compare(testCase.colorOf(menu.drawer.background).toString(), Qt.color(scheme.surfaceContainerLow).toString());
        compare(testCase.colorOf(menu.songs.indicatorItem).toString(), Qt.color(scheme.secondaryContainer).toString());
        compare(testCase.colorOf(menu.songs.iconItem).toString(), Qt.color(scheme.onSecondaryContainer).toString());
        compare(testCase.colorOf(menu.songs.labelItem).toString(), Qt.color(scheme.onSecondaryContainer).toString());
        compare(testCase.colorOf(menu.search.iconItem).toString(), Qt.color(variant).toString());
        compare(testCase.colorOf(menu.search.labelItem).toString(), Qt.color(variant).toString());
        menu.search.enabled = false;
        compare(testCase.colorOf(menu.search.iconItem).toString(), Qt.color(disabled).toString());
        compare(testCase.colorOf(menu.search.labelItem).toString(), Qt.color(disabled).toString());
        menu.songs.enabled = false;
        compare(testCase.colorOf(menu.songs.labelItem).toString(), Qt.color(disabled).toString());
        menu.drawer.indicatorColor = "#ff0000";
        compare(testCase.colorOf(menu.songs.indicatorItem).toString(), Qt.color("#ff0000").toString());
    }

    // navigation_drawer.dart:425-427
    function test_backgroundColor(): void {
        const menu = make();
        verify(!menu.songs.background.visible);
        menu.songs.backgroundColor = "#00ff00";
        openFully(menu);
        verify(menu.songs.background.visible);
        compare(placeOf(menu.songs.background), Qt.rect(0, 0, 304, 56));
    }

    // navigation_drawer.dart:142-154, 180
    function test_choice(): void {
        const menu = make();
        openFully(menu);
        compare(menu.songs.selected, true);
        mouseClick(menu.search);
        compare(menu.told, [1]);
        compare(menu.drawer.selectedIndex, 0);
        compare(menu.songs.selected, true);
        menu.drawer.selectedIndex = 1;
        compare(menu.songs.selected, false);
        compare(menu.search.selected, true);
        compare((menu.search.iconItem as Icon).name, "home");
        mouseClick(menu.search);
        mouseClick(menu.settings);
        compare(menu.told, [1, 1, 2]);
        menu.drawer.selectedIndex = -1;
        compare(menu.search.selected, false);
        compare((menu.search.iconItem as Icon).name, "search");
        menu.settings.enabled = false;
        mouseClick(menu.settings);
        compare(menu.told, [1, 1, 2]);
    }

    // The padding beside a tile is no part of it (navigation_drawer.dart:415-423)
    function test_tapBesideTheTile(): void {
        const menu = make();
        openFully(menu);
        mouseClick(testCase, 6, 80);
        compare(menu.told, []);
        mouseClick(testCase, 14, 84);
        compare(menu.told, [1]);
    }

    function test_countsWhatARepeaterMakes(): void {
        const menu = make();
        compare(menu.settings.count, 3);
        compare(menu.settings.index, 2);
        menu.extra.model = 2;
        compare(menu.songs.count, 5);
        const first = menu.extra.itemAt(0) as NavigationDrawerDestination;
        const second = menu.extra.itemAt(1) as NavigationDrawerDestination;
        tryCompare(first, "index", 3);
        tryCompare(second, "index", 4);
        openFully(menu);
        mouseClick(second);
        compare(menu.told, [4]);
        menu.extra.model = 0;
        tryCompare(menu.songs, "count", 3);
    }

    // navigation_drawer.dart:197-210
    function test_headerAndFooter(): void {
        const menu = make();
        const header = createTemporaryObject(headerComponent, menu) as Rectangle;
        const footer = createTemporaryObject(headerComponent, menu) as Rectangle;
        footer.width = Qt.binding(() => footer.parent.width);
        menu.drawer.header = header;
        menu.drawer.footer = footer;
        openFully(menu);
        compare(placeOf(header), Qt.rect(102, 0, 100, 40));
        compare(placeOf(footer), Qt.rect(0, 560, 304, 40));
        compare(placeOf(menu.songs).y, 40);
        compare(menu.drawer.flickable.height, 520);
    }

    function test_scrolls(): void {
        const menu = make();
        menu.extra.model = 20;
        openFully(menu);
        const flick = menu.drawer.flickable;
        verify(flick.contentHeight > flick.height);
        const last = menu.extra.itemAt(19);
        last.forceActiveFocus(Qt.TabFocusReason);
        tryVerify(() => placeOf(last).y + 56 <= 600);
        verify(flick.contentY > 0);
        menu.songs.forceActiveFocus(Qt.BacktabFocusReason);
        tryCompare(flick, "contentY", 0);
    }

    function test_keyboard(): void {
        const menu = make();
        openFully(menu);
        keyClick(Qt.Key_Tab);
        verify(menu.songs.activeFocus);
        menu.search.enabled = false;
        keyClick(Qt.Key_Down);
        verify(menu.settings.activeFocus);
        keyClick(Qt.Key_Return);
        keyClick(Qt.Key_Enter);
        keyClick(Qt.Key_Space);
        compare(menu.told, [2, 2, 2]);
        keyClick(Qt.Key_Up);
        verify(menu.songs.activeFocus);
        keyClick(Qt.Key_Up);
        verify(menu.songs.activeFocus);
        mouseClick(menu.settings);
        verify(menu.songs.activeFocus);
    }

    // navigation_drawer.dart:460-476
    function test_accessible(): void {
        const menu = make();
        compare(menu.search.Accessible.role, Accessible.PageTab);
        compare(menu.search.Accessible.name, "Search");
        compare(menu.search.Accessible.description, "Tab 2 of 3");
        compare(menu.search.Accessible.selected, false);
        compare(menu.songs.Accessible.selected, true);
        compare(menu.songs.Accessible.checked, true);
        openFully(menu);
        menu.search.Accessible.pressAction();
        compare(menu.told, [1]);
        menu.search.enabled = false;
        menu.search.Accessible.pressAction();
        compare(menu.told, [1]);
    }

    function drag(x: real, y: real, byX: real, byY: real): void {
        const touch = touchEvent(testCase);
        touch.press(0, testCase, x, y).commit();
        for (let i = 1; i <= 10; ++i) {
            wait(8);
            touch.move(0, testCase, x + byX * i / 10, y + byY * i / 10).commit();
        }
        touch.release(0, testCase, x + byX, y + byY).commit();
    }

    function cleanup(): void {
        const margins = testCase.Window.contentItem.SafeArea.additionalMargins;
        margins.left = 0;
        margins.top = 0;
        margins.bottom = 0;
    }

    // drawer.dart:802-811
    function test_dragFromADestination(): void {
        const menu = make();
        openFully(menu);
        drag(200, 84, -120, 0);
        verify(!menu.drawer.isDrawerOpen);
        compare(menu.told, []);
        tryCompare(menu.drawer, "visible", false);
    }

    // The list has a drag up and down, and the next opening begins at its top (drawer.dart:721-740)
    function test_dragOfTheList(): void {
        const menu = make();
        menu.extra.model = 20;
        openFully(menu);
        const drawer = menu.drawer;
        let lowest = 1;
        const note = () => lowest = Math.min(lowest, drawer.position);
        drawer.positionChanged.connect(note);
        drag(200, 400, 0, -200);
        verify(drawer.flickable.contentY > 100);
        compare(lowest, 1);
        verify(drawer.isDrawerOpen);
        compare(menu.told, []);
        drawer.close();
        tryCompare(drawer, "visible", false);
        openFully(menu);
        compare(drawer.flickable.contentY, 0);
    }

    // A mouse does not drag the list (flutter 3.47.9: widgets/scroll_configuration.dart:29-38,
    // 120), its wheel scrolls it, and the drawer has its drag sideways (drawer.dart:802-811)
    function test_mouseOnTheList(): void {
        const menu = make();
        menu.extra.model = 20;
        openFully(menu);
        const flickable = menu.drawer.flickable;
        mousePress(testCase, 200, 400);
        for (let y = 390; y >= 200; y -= 10)
            mouseMove(testCase, 200, y, 8);
        compare(flickable.contentY, 0);
        mouseRelease(testCase, 200, 200);
        wait(50);
        compare(flickable.contentY, 0);
        compare(menu.told, []);
        verify(menu.drawer.isDrawerOpen);
        mouseWheel(testCase, 200, 400, 0, -120);
        tryVerify(() => flickable.contentY > 0);
        mousePress(testCase, 200, 300);
        for (let x = 190; x >= 20; x -= 10)
            mouseMove(testCase, x, 300, 8);
        mouseRelease(testCase, 20, 300);
        verify(!menu.drawer.isDrawerOpen);
        compare(menu.told, []);
        tryCompare(menu.drawer, "visible", false);
    }

    // A drag that goes more up than sideways is the list's
    function test_slantingDragOfTheList(): void {
        const menu = make();
        menu.extra.model = 20;
        openFully(menu);
        const drawer = menu.drawer;
        let lowest = 1;
        drawer.positionChanged.connect(() => lowest = Math.min(lowest, drawer.position));
        drag(200, 400, -150, -200);
        verify(drawer.flickable.contentY > 100);
        compare(lowest, 1);
        verify(drawer.isDrawerOpen);
        // also when a list at rest has it in one move
        tryCompare(drawer.flickable, "moving", false);
        const before = 100;
        drawer.flickable.contentY = before;
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 200, 400).commit();
        for (let i = 1; i <= 3; ++i) {
            wait(20);
            touch.move(0, testCase, 200 - 60 * i, 400 - 80 * i).commit();
        }
        touch.release(0, testCase, 20, 160).commit();
        verify(drawer.flickable.contentY > before);
        compare(lowest, 1);
        verify(drawer.isDrawerOpen);
    }

    function test_dragAtTheEndOfTheList_data(): var {
        const rows = [];
        for (const [place, extra, atEnd, up] of [["top, down", 20, false, false], ["bottom, up", 20, true, true], ["short, down", 0, false, false], ["short, up", 0, false, true]]) {
            rows.push({
                tag: "list " + place,
                extra: extra,
                atEnd: atEnd,
                byX: -80,
                byY: up ? -300 : 300,
                y: up ? 450 : 100,
                moves: false
            }, {
                tag: "sideways, " + place,
                extra: extra,
                atEnd: atEnd,
                byX: -190,
                byY: up ? -60 : 60,
                y: up ? 450 : 100,
                moves: true
            });
        }
        return rows;
    }

    // The source's list has a drag that goes up or down first also where it cannot go that way
    // (navigation_drawer.dart:205; flutter 3.47.9: widgets/scroll_view.dart:140-147), where Qt's
    // takes none; one that goes sideways moves the drawer there too
    function test_dragAtTheEndOfTheList(row: var): void {
        const menu = make();
        menu.extra.model = row.extra;
        openFully(menu);
        const drawer = menu.drawer;
        const flickable = drawer.flickable;
        compare(flickable.boundsBehavior, Flickable.StopAtBounds);
        compare(flickable.contentHeight > flickable.height, row.extra > 0);
        if (row.atEnd)
            flickable.contentY = flickable.contentHeight - flickable.height;
        const before = flickable.contentY;
        let lowest = 1;
        drawer.positionChanged.connect(() => lowest = Math.min(lowest, drawer.position));
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 200, row.y).commit();
        for (let i = 1; i <= 40; ++i) {
            wait(8);
            touch.move(0, testCase, 200 + row.byX * i / 40, row.y + row.byY * i / 40).commit();
        }
        wait(60);
        touch.release(0, testCase, 200 + row.byX, row.y + row.byY).commit();
        compare(flickable.contentY, before);
        compare(menu.told, []);
        if (row.moves) {
            verify(lowest < 0.6);
            verify(!drawer.isDrawerOpen);
            tryCompare(drawer, "visible", false);
        } else {
            compare(lowest, 1);
            verify(drawer.isDrawerOpen);
        }
    }

    // The source's list is not dragged by a mouse, so the drawer has every drag of one
    function test_slantingMouseOnTheList(): void {
        const menu = make();
        openFully(menu);
        mousePress(testCase, 250, 200);
        for (let i = 1; i <= 20; ++i)
            mouseMove(testCase, 250 - 10.5 * i, 200 + 14 * i, 8);
        mouseMove(testCase, 40, 480, 60);
        mouseRelease(testCase, 40, 480);
        verify(!menu.drawer.isDrawerOpen);
        tryCompare(menu.drawer, "visible", false);
    }

    // SafeArea(bottom: false) (navigation_drawer.dart:197-198), the list's own inset
    function test_insets(): void {
        const menu = make();
        const margins = testCase.Window.contentItem.SafeArea.additionalMargins;
        margins.left = 40;
        margins.top = 30;
        margins.bottom = 20;
        openFully(menu);
        compare(placeOf(menu.songs), Qt.rect(52, 30, 240, 56));
        compare(menu.drawer.flickable.bottomMargin, 20);
        compare(menu.drawer.flickable.height, 570);
        compare(placeOf(menu.drawer.background), Qt.rect(0, 0, 304, 600));
    }

    Component {
        id: wideHeaderComponent

        NavigationDrawer {
            Theme.platform: Theme.Android
            header: Item {
                width: parent ? parent.width : 0
                height: 20
            }

            NavigationDrawerDestination {
                text: "Songs"
                icon.name: "library_music"
            }
        }
    }

    function test_headerAsWideAsTheDrawer(): void {
        failOnWarning(/TypeError/);
        const drawer = createTemporaryObject(wideHeaderComponent, testCase) as NavigationDrawer;
        drawer.open();
        tryCompare(drawer, "position", 1);
        compare(drawer.header.width, 304);
    }
}
