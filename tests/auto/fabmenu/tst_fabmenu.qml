// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// ToggleFloatingActionButton, FloatingActionButtonMenuItem and FloatingActionButtonMenu at
// rest: the sizes, the places, the colors and the keys, against the numbers of the origin
// (compose material3: FloatingActionButtonMenu.kt, tokens/FabMenuBaselineTokens.kt,
// tokens/FabBaselineTokens.kt, tokens/FabMediumTokens.kt, tokens/FabLargeTokens.kt,
// tokens/FabPrimaryContainerTokens.kt). What moves is in tst_fabmenuspring.cpp and
// tst_fabmenustagger.cpp.
TestCase {
    id: testCase

    // containerSize(), containerSizeMedium() and containerSizeLarge() with their corners and
    // icons (FloatingActionButtonMenu.kt:591-626, 713-734)
    readonly property list<var> sizes: [
        {
            name: "baseline",
            size: ToggleFloatingActionButton.Baseline,
            side: 56,
            corner: 16,
            icon: 24
        },
        {
            name: "medium",
            size: ToggleFloatingActionButton.Medium,
            side: 80,
            corner: 20,
            icon: 28
        },
        {
            name: "large",
            size: ToggleFloatingActionButton.Large,
            side: 96,
            corner: 28,
            icon: 36
        }
    ]

    width: 500
    height: 700
    visible: true
    when: windowShown
    name: "FabMenu"

    function createToggle(properties: var): ToggleFloatingActionButton {
        const item = createTemporaryObject(toggleComponent, testCase, properties ?? {}) as ToggleFloatingActionButton;
        verify(item);
        return item;
    }

    function createItem(properties: var): FloatingActionButtonMenuItem {
        const item = createTemporaryObject(itemComponent, testCase, properties ?? {}) as FloatingActionButtonMenuItem;
        verify(item);
        return item;
    }

    function createMenu(properties: var): ThreeItems {
        const item = createTemporaryObject(menuComponent, testCase, properties ?? {}) as ThreeItems;
        verify(item);
        return item;
    }

    function sameColor(a: color, b: color): bool {
        return Qt.colorEqual(a, b);
    }

    function itemsOf(menu: FloatingActionButtonMenu): list<Item> {
        const items = [];
        for (let i = 0; i < menu.count; ++i)
            items.push(menu.itemAt(i));
        return items;
    }

    Component {
        id: toggleComponent

        ToggleFloatingActionButton {
            icon.name: "add"
            checkedIconName: "close"
            text: "Toggle menu"
        }
    }

    Component {
        id: itemComponent

        FloatingActionButtonMenuItem {
            id: item
            property alias iconName: item.icon.name
        }
    }

    // A menu of three items with its button
    component ThreeItems: FloatingActionButtonMenu {
        id: menu

        property alias fab: fab
        property int clicks: 0
        // made expanded, so that all is there at once
        property bool checkedAtFirst: false

        expanded: fab.checked

        button: ToggleFloatingActionButton {
            id: fab

            icon.name: "add"
            checkedIconName: "close"
            text: "Toggle menu"
            checked: menu.checkedAtFirst
        }

        FloatingActionButtonMenuItem {
            text: "Reply"
            icon.name: "reply"
            onClicked: ++menu.clicks
        }

        FloatingActionButtonMenuItem {
            text: "Forward to somebody"
            icon.name: "forward"
        }

        FloatingActionButtonMenuItem {
            text: "Archive"
            icon.name: "archive"
        }
    }

    // A menu whose items a Repeater makes
    component RepeatedItems: FloatingActionButtonMenu {
        id: repeated

        property int entries: 3

        expanded: true

        button: ToggleFloatingActionButton {
            icon.name: "add"
            text: "Toggle menu"
            checked: true
        }

        Repeater {
            model: repeated.entries

            FloatingActionButtonMenuItem {
                required property int index

                text: "Entry " + index
            }
        }
    }

    // A menu in a focus scope, and a button outside it
    component Scoped: Item {
        property alias scope: scope
        property alias menu: scoped
        property alias outside: outside

        FocusScope {
            id: scope

            width: 300
            height: 400

            ThreeItems {
                id: scoped

                checkedAtFirst: true
            }
        }

        ToggleFloatingActionButton {
            id: outside

            x: 320
            icon.name: "add"
            text: "Outside"
        }
    }

    Component {
        id: scopeComponent

        Scoped {}
    }

    Component {
        id: repeaterComponent

        RepeatedItems {}
    }

    Component {
        id: menuComponent

        ThreeItems {}
    }

    SignalSpy {
        id: clickedSpy

        signalName: "clicked"
    }

    function test_toggleDefaults() {
        const fab = createToggle();
        compare(fab.sizeVariant, ToggleFloatingActionButton.Baseline);
        compare(fab.checkable, true);
        compare(fab.checked, false);
        compare(fab.checkedProgress, 0);
        compare(fab.moving, false);
        // contentAlignment = Alignment.TopEnd (FloatingActionButtonMenu.kt:450)
        compare(fab.contentAlignment, Qt.AlignTop | Qt.AlignRight);
        compare(fab.focusPolicy, Qt.TabFocus);
        verify(fab.background);
        verify(fab.iconItem);
    }

    function test_toggleSize_data(): list<var> {
        const rows = [];
        for (const size of testCase.sizes) {
            for (const checked of [false, true]) {
                for (const mirrored of [false, true])
                    rows.push(Object.assign({
                        tag: size.name + (checked ? ", checked" : "") + (mirrored ? ", mirrored" : ""),
                        checked: checked,
                        mirrored: mirrored
                    }, size));
            }
        }
        return rows;
    }

    // The control keeps the size of the unchecked button (:517-518); its container is that
    // size with its corners, and checked a circle of 56 at the top and the end with an icon
    // of 20 in its middle (:586-626, 730-734; tokens/FabMenuBaselineTokens.kt:30-31, 39-40)
    function test_toggleSize(data: var) {
        const fab = createToggle({
            sizeVariant: data.size,
            checked: data.checked
        });
        fab.LayoutMirroring.enabled = data.mirrored;
        compare(fab.implicitWidth, data.side);
        compare(fab.implicitHeight, data.side);
        compare(fab.width, data.side);
        compare(fab.checkedProgress, data.checked ? 1 : 0);
        const container = fab.background as Rectangle;
        const side = data.checked ? 56 : data.side;
        compare(container.width, side);
        compare(container.height, side);
        compare(container.y, 0);
        compare(container.x, data.mirrored ? 0 : data.side - side);
        compare(container.radius, data.checked ? 28 : data.corner);
        const icon = fab.iconItem as Icon;
        const iconSide = data.checked ? 20 : data.icon;
        compare(icon.size, iconSide);
        compare(icon.width, iconSide);
        compare(icon.name, data.checked ? "close" : "add");
        const at = icon.mapToItem(fab, 0, 0);
        compare(at.x, container.x + (side - iconSide) / 2);
        compare(at.y, (side - iconSide) / 2);
    }

    function test_toggleColors_data(): list<var> {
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

    // containerColor() and iconColor() (:580-584, 611-615), the shadow of the elevation 6
    // (:537, 735-736) in every state
    function test_toggleColors(data: var) {
        const fab = createToggle();
        fab.Theme.brightness = data.brightness;
        const scheme = fab.Theme.colorScheme;
        const container = fab.background as ButtonContainer;
        const icon = fab.iconItem as Icon;
        verify(sameColor(container.color, scheme.primaryContainer));
        verify(sameColor(icon.color, scheme.onPrimaryContainer));
        compare(container.elevation, 6);
        verify(sameColor(container.shadowColor, scheme.shadow));
        verify(sameColor(container.overlayColor, scheme.onSurface));
        fab.enabled = false;
        verify(sameColor(container.color, scheme.primaryContainer));
        compare(container.elevation, 6);
        fab.enabled = true;
        const checked = createToggle({
            checked: true
        });
        checked.Theme.brightness = data.brightness;
        verify(sameColor((checked.background as ButtonContainer).color, scheme.primary));
        verify(sameColor((checked.iconItem as Icon).color, scheme.onPrimary));
        compare((checked.background as ButtonContainer).elevation, 6);
        // colors of an app's own
        checked.checkedBackgroundColor = "#102030";
        checked.checkedForegroundColor = "#405060";
        verify(sameColor((checked.background as ButtonContainer).color, "#102030"));
        verify(sameColor((checked.iconItem as Icon).color, "#405060"));
        fab.backgroundColor = "#a0b0c0";
        fab.foregroundColor = "#d0e0f0";
        verify(sameColor(container.color, "#a0b0c0"));
        verify(sameColor(icon.color, "#d0e0f0"));
    }

    function test_toggleWithoutCheckedIcon() {
        const fab = createToggle({
            checkedIconName: "",
            checked: true
        });
        compare((fab.iconItem as Icon).name, "add");
    }

    function test_toggleContentAlignment_data(): list<var> {
        return [
            {
                tag: "top end",
                alignment: Qt.AlignTop | Qt.AlignRight,
                mirrored: false,
                x: 40,
                y: 0
            },
            {
                tag: "top end, mirrored",
                alignment: Qt.AlignTop | Qt.AlignRight,
                mirrored: true,
                x: 0,
                y: 0
            },
            {
                tag: "bottom start",
                alignment: Qt.AlignBottom | Qt.AlignLeft,
                mirrored: false,
                x: 0,
                y: 40
            },
            {
                tag: "bottom start, mirrored",
                alignment: Qt.AlignBottom | Qt.AlignLeft,
                mirrored: true,
                x: 40,
                y: 40
            },
            {
                tag: "center",
                alignment: Qt.AlignVCenter | Qt.AlignHCenter,
                mirrored: false,
                x: 20,
                y: 20
            }
        ];
    }

    // The checked container of a large button, 56 in a box of 96 (:517-518)
    function test_toggleContentAlignment(data: var) {
        const fab = createToggle({
            sizeVariant: ToggleFloatingActionButton.Large,
            checked: true,
            contentAlignment: data.alignment
        });
        fab.LayoutMirroring.enabled = data.mirrored;
        compare(fab.width, 96);
        compare(fab.background.x, data.x);
        compare(fab.background.y, data.y);
        compare(fab.background.width, 56);
    }

    // toggleable is on the container, not on the box around it (:548-553)
    function test_toggleTakesPressOnItsContainer() {
        const fab = createToggle({
            sizeVariant: ToggleFloatingActionButton.Large,
            checked: true
        });
        // the box of 96 below and before the circle of 56 at its top and end
        mouseClick(fab, 10, 86);
        compare(fab.checked, true);
        mouseClick(fab, 96 - 28, 28);
        compare(fab.checked, false);
    }

    function test_toggleKeys_data(): list<var> {
        return [
            {
                tag: "space",
                key: Qt.Key_Space
            },
            {
                tag: "return",
                key: Qt.Key_Return
            },
            {
                tag: "enter",
                key: Qt.Key_Enter
            }
        ];
    }

    function test_toggleKeys(data: var) {
        const fab = createToggle();
        clickedSpy.target = fab;
        clickedSpy.clear();
        fab.forceActiveFocus(Qt.TabFocusReason);
        verify(fab.activeFocus);
        keyClick(data.key);
        compare(fab.checked, true);
        compare(clickedSpy.count, 1);
        keyClick(data.key);
        compare(fab.checked, false);
        compare(clickedSpy.count, 2);
        clickedSpy.target = null;
    }

    function test_itemDefaults() {
        const item = createItem({
            text: "Reply",
            iconName: "reply"
        });
        // FabMenuItemHeight, the paddings and the gap (:394-404, 743-754;
        // tokens/FabMenuBaselineTokens.kt:48-49, 54-55, 57-64)
        compare(item.implicitHeight, 56);
        compare(item.height, 56);
        const label = item.labelItem as Text;
        const icon = item.iconItem as Icon;
        verify(label);
        verify(icon);
        compare(icon.size, 24);
        compare(item.implicitWidth, 24 + 24 + 8 + label.implicitWidth + 24);
        compare(icon.mapToItem(item, 0, 0).x, 24);
        compare(icon.mapToItem(item, 0, 0).y, (56 - 24) / 2);
        compare(label.mapToItem(item, 0, 0).x, 24 + 24 + 8);
        // MaterialTheme.typography.titleMedium (:408)
        compare(label.font.pixelSize, item.Theme.textTheme.titleMedium.font.pixelSize);
        compare(label.font.weight, item.Theme.textTheme.titleMedium.font.weight);
        compare(label.height, item.Theme.textTheme.titleMedium.pixelLineHeightFor(label.font.pixelSize));
        // ListItemContainerShape, full (:378; tokens/FabMenuBaselineTokens.kt:51-52), and no
        // shadow (:350-381)
        const container = item.background as ButtonContainer;
        compare(container.radius, Shapes.full);
        compare(container.elevation, 0);
        compare(container.width, item.width);
        compare(container.height, 56);
        compare(item.focusPolicy, Qt.TabFocus);
    }

    function test_itemMirrored() {
        const item = createItem({
            text: "Reply",
            iconName: "reply"
        });
        item.LayoutMirroring.enabled = true;
        const label = item.labelItem as Text;
        const icon = item.iconItem as Icon;
        compare(icon.mapToItem(item, 0, 0).x, item.width - 24 - 24);
        compare(label.mapToItem(item, 0, 0).x, 24);
    }

    function test_itemWidths_data(): list<var> {
        return [
            {
                tag: "nothing",
                text: "",
                icon: "",
                width: 56
            },
            {
                tag: "an icon",
                text: "",
                icon: "reply",
                width: 72
            }
        ];
    }

    // sizeIn(minWidth = 56) (:394, 743-744)
    function test_itemWidths(data: var) {
        const item = createItem({
            text: data.text,
            iconName: data.icon
        });
        compare(item.implicitWidth, data.width);
        compare(item.implicitHeight, 56);
    }

    function test_itemColors_data(): list<var> {
        return test_toggleColors_data();
    }

    // containerColor and contentColor (:336-337)
    function test_itemColors(data: var) {
        const item = createItem({
            text: "Reply",
            iconName: "reply"
        });
        item.Theme.brightness = data.brightness;
        const scheme = item.Theme.colorScheme;
        const container = item.background as ButtonContainer;
        verify(sameColor(container.color, scheme.primaryContainer));
        verify(sameColor(container.overlayColor, scheme.onPrimaryContainer));
        tryVerify(() => testCase.sameColor((item.labelItem as Text).color, scheme.onPrimaryContainer));
        tryVerify(() => testCase.sameColor((item.iconItem as Icon).color, scheme.onPrimaryContainer));
        item.enabled = false;
        verify(sameColor(container.color, scheme.primaryContainer));
        item.backgroundColor = "#102030";
        verify(sameColor(container.color, "#102030"));
    }

    function test_itemNarrower_data(): list<var> {
        return [
            {
                tag: "end",
                mirrored: false
            },
            {
                tag: "end, mirrored",
                mirrored: true
            }
        ];
    }

    // An item that is narrower than its content: the content keeps its size and stands at
    // the side of the alignment, the end by default (:384-393), and is cut
    function test_itemNarrower(data: var) {
        const item = createItem({
            text: "Reply",
            iconName: "reply"
        });
        item.LayoutMirroring.enabled = data.mirrored;
        const natural = item.implicitWidth;
        const label = item.labelItem as Text;
        const labelWidth = label.width;
        item.width = natural / 2;
        compare(item.clip, true);
        compare(label.width, labelWidth);
        if (data.mirrored)
            compare(label.mapToItem(item, 0, 0).x, 24);
        else
            compare(label.mapToItem(item, 0, 0).x + labelWidth, natural / 2 - 24);
        // and wider, where a spring goes beyond its end
        item.width = natural + 10;
        if (data.mirrored)
            compare(label.mapToItem(item, 0, 0).x, 24);
        else
            compare(label.mapToItem(item, 0, 0).x + labelWidth, natural + 10 - 24);
    }

    // Collapsed: the button with 16 at its sides and below it (:127, 160, 168-177)
    function test_menuCollapsed() {
        const menu = createMenu();
        compare(menu.expanded, false);
        compare(menu.count, 3);
        compare(menu.shownCount, 0);
        compare(menu.horizontalAlignment, Qt.AlignRight);
        compare(menu.implicitWidth, 56 + 32);
        compare(menu.implicitHeight, 56 + 16);
        compare(menu.width, 88);
        compare(menu.height, 72);
        compare(menu.fab.x, 16);
        compare(menu.fab.y, 0);
        for (const item of itemsOf(menu)) {
            compare(item.visible, false);
            compare(item.width, 0);
        }
        compare(menu.button, menu.fab);
    }

    function test_menuExpanded_data(): list<var> {
        const rows = [];
        for (const alignment of [
            {
                name: "end",
                value: Qt.AlignRight
            },
            {
                name: "start",
                value: Qt.AlignLeft
            },
            {
                name: "center",
                value: Qt.AlignHCenter
            }
        ]) {
            for (const mirrored of [false, true]) {
                const left = alignment.value === Qt.AlignHCenter ? "center" : (alignment.value === Qt.AlignLeft) !== mirrored ? "left" : "right";
                rows.push({
                    tag: alignment.name + (mirrored ? ", mirrored" : ""),
                    alignment: alignment.value,
                    mirrored: mirrored,
                    side: left
                });
            }
        }
        return rows;
    }

    // Made expanded, all is there: the items from the top, 4 apart, the last one 8 above the
    // button, which stands 16 above the bottom (:160, 185-188, 266-305;
    // tokens/FabMenuBaselineTokens.kt:24-25, 42-43), all at the side of the alignment
    // (:120, 181, 186, 299)
    function test_menuExpanded(data: var) {
        const menu = createMenu({
            horizontalAlignment: data.alignment,
            checkedAtFirst: true
        });
        menu.LayoutMirroring.enabled = data.mirrored;
        menu.forceLayout();
        compare(menu.expanded, true);
        compare(menu.shownCount, 3);
        compare(menu.moving, false);
        const items = itemsOf(menu);
        let widest = 0;
        for (const item of items) {
            compare(item.visible, true);
            compare(item.opacity, 1);
            compare(item.width, item.implicitWidth);
            compare(item.height, 56);
            widest = Math.max(widest, item.width);
        }
        verify(widest > 56);
        compare(menu.implicitWidth, widest + 32);
        compare(menu.implicitHeight, 3 * 56 + 2 * 4 + 8 + 56 + 16);
        compare(menu.width, menu.implicitWidth);
        compare(menu.height, menu.implicitHeight);
        for (let i = 0; i < 3; ++i) {
            compare(items[i].y, i * 60);
            const x = data.side === "left" ? 16 : data.side === "center" ? 16 + (widest - items[i].width) / 2 : 16 + widest - items[i].width;
            compare(items[i].x, x);
        }
        compare(menu.fab.y, menu.height - 16 - 56);
        compare(menu.fab.y - (items[2].y + 56), 8);
        compare(menu.fab.x, data.side === "left" ? 16 : data.side === "center" ? 16 + (widest - 56) / 2 : 16 + widest - 56);
        compare(menu.effectiveHorizontalAlignment, data.side === "left" ? Qt.AlignLeft : data.side === "center" ? Qt.AlignHCenter : Qt.AlignRight);
    }

    // In an item that is larger than the menu: at the bottom and at the side of the alignment
    function test_menuInALargerItem() {
        const menu = createMenu({
            width: 400,
            height: 500,
            checkedAtFirst: true
        });
        menu.forceLayout();
        const items = itemsOf(menu);
        compare(menu.fab.x, 400 - 16 - 56);
        compare(menu.fab.y, 500 - 16 - 56);
        compare(items[2].y + 56, 500 - 16 - 56 - 8);
        compare(items[0].x + items[0].width, 400 - 16);
        menu.horizontalAlignment = Qt.AlignLeft;
        menu.forceLayout();
        compare(menu.fab.x, 16);
        compare(items[0].x, 16);
    }

    // Without a button the menu is its items (:164-174, 273-279)
    function test_menuWithoutButton() {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        menu.fab.visible = false;
        menu.forceLayout();
        const items = itemsOf(menu);
        compare(menu.count, 3);
        compare(menu.implicitHeight, 3 * 56 + 2 * 4);
        compare(items[2].y + 56, menu.height);
    }

    function test_menuClick() {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        mouseClick(menu.itemAt(0));
        compare(menu.clicks, 1);
        // the menu does not close by itself
        compare(menu.expanded, true);
        mouseClick(menu.fab);
        compare(menu.expanded, false);
    }

    function test_menuKeys_data(): list<var> {
        return [
            {
                tag: "tab",
                key: Qt.Key_Tab,
                modifiers: Qt.NoModifier
            },
            {
                tag: "down",
                key: Qt.Key_Down,
                modifiers: Qt.NoModifier
            },
            {
                tag: "down of the number pad",
                key: Qt.Key_Down,
                modifiers: Qt.KeypadModifier
            }
        ];
    }

    // From the button to the first item at the top while the menu is expanded (:138-152),
    // on through the items and from the last one to the button, which stands after them
    // (:129-155)
    function test_menuKeys(data: var) {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        const items = itemsOf(menu);
        menu.fab.forceActiveFocus(Qt.TabFocusReason);
        verify(menu.fab.activeFocus);
        keyClick(data.key, data.modifiers);
        verify(items[0].activeFocus);
        verify((items[0] as T.Button).visualFocus);
        keyClick(Qt.Key_Tab);
        verify(items[1].activeFocus);
        keyClick(Qt.Key_Tab);
        verify(items[2].activeFocus);
        keyClick(Qt.Key_Tab);
        verify(menu.fab.activeFocus);
        // and back
        keyClick(Qt.Key_Backtab);
        verify(items[2].activeFocus);
        keyClick(Qt.Key_Tab);
        verify(menu.fab.activeFocus);
        // Shift+Tab is no key of the menu's: back to the item before the button
        keyClick(Qt.Key_Tab, Qt.ShiftModifier);
        verify(items[2].activeFocus);
    }

    // An item that goes while it has the focus gives it to the button: Qt would leave it on
    // the item that is no longer seen, and Space or Return would click it again
    function test_focusGoesToTheButtonAtCollapse() {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        const first = menu.itemAt(0);
        first.forceActiveFocus(Qt.TabFocusReason);
        verify(first.activeFocus);
        menu.fab.checked = false;
        tryVerify(() => !first.visible);
        verify(!first.activeFocus);
        verify(menu.fab.activeFocus);
        verify(menu.fab.visualFocus);
        keyClick(Qt.Key_Return);
        compare(menu.clicks, 0);
        compare(menu.fab.checked, true);
    }

    // An item that has the focus of a focus scope that is not the active one would get the
    // keys when the scope becomes active: it does not keep that focus when it goes
    function test_focusOfAScopeLeavesAnItemThatGoes() {
        const scene = createTemporaryObject(scopeComponent, testCase) as Scoped;
        verify(scene);
        const menu = scene.menu;
        menu.forceLayout();
        const first = menu.itemAt(0);
        scene.outside.forceActiveFocus(Qt.TabFocusReason);
        first.focus = true;
        verify(first.focus);
        verify(!first.activeFocus);
        verify(scene.outside.activeFocus);
        menu.fab.checked = false;
        tryVerify(() => !first.visible);
        // the active focus stays where it is
        verify(scene.outside.activeFocus);
        verify(!first.focus);
        scene.scope.forceActiveFocus();
        verify(!first.activeFocus);
        keyClick(Qt.Key_Return);
        compare(menu.clicks, 0);
    }

    function waitForRest(menu: FloatingActionButtonMenu) {
        tryVerify(() => !menu.moving && menu.shownCount === (menu.expanded ? menu.count : 0));
        tryVerify(() => !menu.moving);
    }

    // An item that an app hides is no item, also one it hides while the menu is collapsed and
    // has hidden it itself; shown again, it is one again
    function test_appHidesAnItemWhileCollapsed() {
        const menu = createMenu();
        const items = itemsOf(menu);
        items[1].visible = false;
        menu.fab.checked = true;
        waitForRest(menu);
        compare(menu.count, 2);
        compare(menu.shownCount, 2);
        compare(items[1].visible, false);
        compare(items[0].visible, true);
        compare(items[2].visible, true);
        compare(menu.implicitHeight, 2 * 56 + 4 + 8 + 56 + 16);
        compare(items[2].y - items[0].y, 60);
        menu.fab.checked = false;
        waitForRest(menu);
        items[1].visible = true;
        // an item again, and so kept where nothing sees it
        tryCompare(items[1], "visible", false);
        compare(menu.count, 3);
        menu.fab.checked = true;
        waitForRest(menu);
        compare(menu.count, 3);
        compare(items[1].visible, true);
        compare(items[1].opacity, 1);
        compare(items[1].y - items[0].y, 60);
        compare(menu.itemAt(1), items[1]);
    }

    function test_appHidesAnItemWhileExpanded() {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        const items = itemsOf(menu);
        items[1].visible = false;
        menu.forceLayout();
        compare(menu.count, 2);
        compare(items[1].visible, false);
        compare(menu.implicitHeight, 2 * 56 + 4 + 8 + 56 + 16);
        waitForRest(menu);
        compare(items[1].visible, false);
        items[1].visible = true;
        menu.forceLayout();
        compare(menu.count, 3);
        compare(menu.itemAt(1), items[1]);
        waitForRest(menu);
        compare(items[1].visible, true);
        compare(items[1].opacity, 1);
        compare(items[1].width, items[1].implicitWidth);
        compare(menu.implicitHeight, 3 * 56 + 2 * 4 + 8 + 56 + 16);
        // and collapsed and expanded again it is still the app's
        menu.fab.checked = false;
        waitForRest(menu);
        menu.fab.checked = true;
        waitForRest(menu);
        compare(menu.count, 3);
        compare(items[1].visible, true);
    }

    // A Repeater is no item, as in Qt's positioners; its delegates are, also those that come
    // and go while the menu is expanded
    function test_repeater() {
        const menu = createTemporaryObject(repeaterComponent, testCase) as FloatingActionButtonMenu;
        verify(menu);
        menu.forceLayout();
        compare(menu.count, 3);
        compare(menu.shownCount, 3);
        compare(menu.implicitHeight, 3 * 56 + 2 * 4 + 8 + 56 + 16);
        compare(menu.itemAt(0).y, 0);
        compare((menu.itemAt(2) as T.Button).text, "Entry 2");
        (menu as RepeatedItems).entries = 4;
        waitForRest(menu);
        compare(menu.count, 4);
        compare(menu.shownCount, 4);
        compare(menu.implicitHeight, 4 * 56 + 3 * 4 + 8 + 56 + 16);
        for (const item of itemsOf(menu)) {
            compare(item.visible, true);
            compare(item.opacity, 1);
        }
        (menu as RepeatedItems).entries = 2;
        waitForRest(menu);
        compare(menu.count, 2);
        compare(menu.implicitHeight, 2 * 56 + 4 + 8 + 56 + 16);
    }

    function test_itemRemovedWhileExpanded() {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        const items = itemsOf(menu);
        items[0].destroy();
        tryCompare(menu, "count", 2);
        waitForRest(menu);
        compare(menu.itemAt(0), items[1]);
        compare(items[1].y, 0);
        compare(items[1].visible, true);
        compare(menu.implicitHeight, 2 * 56 + 4 + 8 + 56 + 16);
    }

    // Another button: the one before it is no item of the menu, and no longer in it
    function test_buttonReplaced() {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        const before = menu.fab;
        const other = createToggle({
            sizeVariant: ToggleFloatingActionButton.Medium
        });
        menu.button = other;
        menu.forceLayout();
        compare(menu.count, 3);
        compare(other.parent, menu);
        compare(before.parent, null);
        compare(menu.implicitHeight, 3 * 56 + 2 * 4 + 8 + 80 + 16);
        compare(other.y, menu.height - 16 - 80);
    }

    // Items that are higher than the room the menu is given are not scrolled: they stand
    // from the bottom upwards and beyond the menu's top
    function test_itemsThatDoNotFit() {
        const menu = createMenu({
            y: 300,
            height: 150,
            checkedAtFirst: true
        });
        menu.forceLayout();
        const items = itemsOf(menu);
        compare(menu.fab.y, 150 - 16 - 56);
        compare(items[2].y + 56, 150 - 16 - 56 - 8);
        compare(items[0].y, 150 - (3 * 56 + 2 * 4 + 8 + 56 + 16));
        verify(items[0].y < 0);
        mouseClick(items[0]);
        compare(menu.clicks, 1);
    }

    // Collapsed, the keys of the button are its own: nothing leads to an item
    function test_menuKeysWhileCollapsed() {
        const menu = createMenu();
        const items = itemsOf(menu);
        // what comes after the menu in the page
        const next = createToggle();
        menu.fab.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Down);
        verify(menu.fab.activeFocus);
        keyClick(Qt.Key_Tab);
        for (const item of items)
            verify(!item.activeFocus);
        verify(next.activeFocus);
    }

    // Escape is the app's: it reaches the menu from its button and from its items
    function test_menuEscapeIsTheApps() {
        const menu = createMenu({
            checkedAtFirst: true
        });
        menu.forceLayout();
        let escapes = 0;
        menu.Keys.escapePressed.connect(() => {
            ++escapes;
        });
        menu.fab.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Escape);
        compare(escapes, 1);
        compare(menu.expanded, true);
        keyClick(Qt.Key_Tab);
        verify(menu.itemAt(0).activeFocus);
        keyClick(Qt.Key_Escape);
        compare(escapes, 2);
    }
}
