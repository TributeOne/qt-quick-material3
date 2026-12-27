// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// HorizontalFloatingToolbar and VerticalFloatingToolbar with a floating action button, and
// FloatingToolbarFloatingActionButton, at rest: the sizes, the places, the colors and the
// keys, against the numbers of the origin (compose material3: FloatingToolbar.kt,
// tokens/FloatingToolbarTokens.kt, tokens/FabBaselineTokens.kt, tokens/FabMediumTokens.kt,
// tokens/ElevationTokens.kt). What moves is in tst_floatingtoolbarfabspring.cpp.
TestCase {
    id: testCase

    width: 700
    height: 700
    visible: true
    when: windowShown
    name: "FloatingToolbarFab"

    component Box: Rectangle {
        width: 48
        height: 48
        color: "#808080"
    }

    component Horizontal: HorizontalFloatingToolbar {
        id: horizontal

        property alias fab: fab
        property alias c1: c1
        property alias c3: c3
        property alias edit: edit
        property alias lead: lead
        property int clicks: 0
        // whether the button expands the toolbar when it gets the focus
        property bool reopens: false

        floatingActionButton: FloatingToolbarFloatingActionButton {
            id: fab

            icon.name: "add"
            text: "Add"
            onClicked: ++horizontal.clicks
            onActiveFocusChanged: {
                if (activeFocus && horizontal.reopens)
                    horizontal.expanded = true;
            }
        }
        leadingContent: [
            Box {
                id: lead
            }
        ]

        Box {
            id: c1
        }
        IconButton {
            id: edit

            width: 48
            height: 48
            icon.name: "edit"
            text: "Edit"
        }
        Box {
            id: c3
        }
    }

    component Vertical: VerticalFloatingToolbar {
        property alias fab: fab
        property alias c1: c1
        property alias c3: c3

        floatingActionButton: FloatingToolbarFloatingActionButton {
            id: fab

            icon.name: "add"
            text: "Add"
        }

        Box {
            id: c1
        }
        Box {}
        Box {
            id: c3
        }
    }

    Component {
        id: horizontalComponent

        Horizontal {}
    }

    Component {
        id: verticalComponent

        Vertical {}
    }

    Component {
        id: fabComponent

        FloatingToolbarFloatingActionButton {
            icon.name: "add"
            text: "Add"
        }
    }

    Component {
        id: boxComponent

        Box {}
    }

    function createHorizontal(properties: var): Horizontal {
        const item = createTemporaryObject(horizontalComponent, testCase, properties ?? {}) as Horizontal;
        verify(item);
        return item;
    }

    function createVertical(properties: var): Vertical {
        const item = createTemporaryObject(verticalComponent, testCase, properties ?? {}) as Vertical;
        verify(item);
        return item;
    }

    function rests(bar: FloatingToolbarLayout): bool {
        return !bar.moving;
    }

    function container(bar: FloatingToolbarLayout): FloatingToolbarContainer {
        return bar.background as FloatingToolbarContainer;
    }

    function fabContainer(fab: FloatingToolbarFloatingActionButton): ButtonContainer {
        return fab.background as ButtonContainer;
    }

    function placeIn(item: Item, bar: Item): point {
        return item.mapToItem(bar, 0, 0);
    }

    function sameColor(a: color, b: color): bool {
        return Qt.colorEqual(a, b);
    }

    function activeItem(): Item {
        return testCase.Window.window.activeFocusItem;
    }

    // The positions of the button (FloatingToolbar.kt:1224-1270), End and Bottom by default
    // (:286-287, 455-456)
    function test_positions_data(): list<var> {
        return [
            {
                tag: "end",
                position: HorizontalFloatingToolbar.End,
                mirrored: false,
                fabAt: 168,
                barAt: 0
            },
            {
                tag: "start",
                position: HorizontalFloatingToolbar.Start,
                mirrored: false,
                fabAt: 0,
                barAt: 64
            },
            {
                tag: "end, mirrored",
                position: HorizontalFloatingToolbar.End,
                mirrored: true,
                fabAt: 0,
                barAt: 64
            },
            {
                tag: "start, mirrored",
                position: HorizontalFloatingToolbar.Start,
                mirrored: true,
                fabAt: 168,
                barAt: 0
            }
        ];
    }

    // Expanded: the toolbar at its own length, 64 high in the 80 of the whole, the button 56
    // at its side with a gap of 8 (:1629-1692; ToolbarToFabGap :1160, FabSizeRange :1153;
    // tokens/FabBaselineTokens.kt:30-31, tokens/FabMediumTokens.kt:29-30)
    function test_positions(data: var) {
        const bar = createHorizontal({
            floatingActionButtonPosition: data.position
        });
        bar.LayoutMirroring.enabled = data.mirrored;
        bar.forceLayout();
        compare(bar.floatingActionButton, bar.fab);
        compare(bar.fab.parent, bar);
        compare(bar.implicitWidth, 160 + 8 + 56);
        compare(bar.implicitHeight, 80);
        compare(bar.expandedProgress, 1);
        compare(bar.fab.x, data.fabAt);
        compare(bar.fab.y, 12);
        compare(bar.fab.width, 56);
        compare(bar.fab.height, 56);
        const box = container(bar);
        compare(box.x, data.barAt);
        compare(box.y, 8);
        compare(box.width, 160);
        compare(box.height, 64);
        compare(box.radius, 32);
        // the content with the padding of 8, from the start of the toolbar
        compare(placeIn(bar.c1, bar).x, data.mirrored ? data.barAt + 160 - 8 - 48 : data.barAt + 8);
        compare(placeIn(bar.c3, bar).x, data.mirrored ? data.barAt + 8 : data.barAt + 160 - 8 - 48);
        compare(placeIn(bar.c1, bar).y, 16);
        // ContainerExpandedElevationWithFab, Level1 (:655-656; tokens/ElevationTokens.kt:27-28)
        compare(bar.containerElevation, 1);
        compare(box.elevation, 1);
        verify(box.shadow !== null);
        // the origin has no leading and no trailing content beside a button (:278-292)
        verify(!bar.leadingItem.visible);
        verify(!bar.lead.visible);
    }

    // Collapsed: no toolbar, and the button 80 (:1629-1630, 1647, 1853-1854, 1870-1871)
    function test_collapsed_data(): list<var> {
        return [
            {
                tag: "end",
                position: HorizontalFloatingToolbar.End,
                fabAt: 144,
                barAt: 160
            },
            {
                tag: "start",
                position: HorizontalFloatingToolbar.Start,
                fabAt: 0,
                barAt: 64
            }
        ];
    }

    function test_collapsed(data: var) {
        const bar = createHorizontal({
            floatingActionButtonPosition: data.position,
            expanded: false
        });
        compare(bar.implicitWidth, 224);
        compare(bar.implicitHeight, 80);
        compare(bar.expandedProgress, 0);
        compare(bar.fab.x, data.fabAt);
        compare(bar.fab.y, 0);
        compare(bar.fab.width, 80);
        compare(bar.fab.height, 80);
        const box = container(bar);
        compare(box.width, 0);
        compare(box.x, data.barAt);
        // ContainerCollapsedElevationWithFab, Level0 (:665-666)
        compare(bar.containerElevation, 0);
        // the content is not there for the keys and for assistive technology
        verify(!bar.contentItem.visible);
        verify(!bar.c1.visible);
    }

    function test_vertical_data(): list<var> {
        return [
            {
                tag: "bottom",
                position: VerticalFloatingToolbar.Bottom,
                expanded: true,
                fabAt: 168,
                side: 56,
                barAt: 0,
                length: 160
            },
            {
                tag: "top",
                position: VerticalFloatingToolbar.Top,
                expanded: true,
                fabAt: 0,
                side: 56,
                barAt: 64,
                length: 160
            },
            {
                tag: "bottom, collapsed",
                position: VerticalFloatingToolbar.Bottom,
                expanded: false,
                fabAt: 144,
                side: 80,
                barAt: 160,
                length: 0
            },
            {
                tag: "top, collapsed",
                position: VerticalFloatingToolbar.Top,
                expanded: false,
                fabAt: 0,
                side: 80,
                barAt: 64,
                length: 0
            }
        ];
    }

    function test_vertical(data: var) {
        const bar = createVertical({
            floatingActionButtonPosition: data.position,
            expanded: data.expanded
        });
        compare(bar.implicitHeight, 224);
        compare(bar.implicitWidth, 80);
        compare(bar.fab.y, data.fabAt);
        compare(bar.fab.x, (80 - data.side) / 2);
        compare(bar.fab.width, data.side);
        compare(bar.fab.height, data.side);
        const box = container(bar);
        compare(box.y, data.barAt);
        compare(box.x, 8);
        compare(box.height, data.length);
        compare(box.width, 64);
        if (data.expanded) {
            compare(placeIn(bar.c1, bar).y, data.barAt + 8);
            compare(placeIn(bar.c1, bar).x, 16);
        }
    }

    // The default is the end and the bottom
    function test_defaultPosition() {
        compare(createHorizontal().floatingActionButtonPosition, HorizontalFloatingToolbar.End);
        compare(createVertical().floatingActionButtonPosition, VerticalFloatingToolbar.Bottom);
        compare(VerticalFloatingToolbar.Top, HorizontalFloatingToolbar.Start);
        compare(VerticalFloatingToolbar.Bottom, HorizontalFloatingToolbar.End);
    }

    // Content of another height: the toolbar is as high as it with the padding and at least
    // 64 (:1648-1656), in the middle of the 80, the items in the middle of the toolbar (:1592)
    function test_contentHeight_data(): list<var> {
        return [
            {
                tag: "lower",
                side: 24,
                height: 64,
                at: 28
            },
            {
                tag: "higher",
                side: 60,
                height: 76,
                at: 10
            }
        ];
    }

    function test_contentHeight(data: var) {
        const bar = createHorizontal();
        bar.c1.height = data.side;
        bar.c3.height = data.side;
        bar.edit.height = data.side;
        bar.forceLayout();
        compare(bar.implicitHeight, 80);
        compare(container(bar).height, data.height);
        compare(container(bar).y, (80 - data.height) / 2);
        compare(placeIn(bar.c1, bar).y, data.at);
        // one that is lower than the others is in their middle
        bar.c3.height = data.side - 10;
        bar.forceLayout();
        compare(placeIn(bar.c3, bar).y, data.at + 5);
    }

    // StandardFloatingActionButton and VibrantFloatingActionButton (:839-911): the container
    // primaryContainer or tertiaryContainer (:1120-1122, 1137-1139), corners of 16
    // (FloatingActionButton.kt:1013-1014; tokens/FabBaselineTokens.kt:27-28), the icon 24 in
    // the middle
    function test_fabColors_data(): list<var> {
        const rows = [];
        for (const dark of [false, true]) {
            for (const vibrant of [false, true]) {
                rows.push({
                    tag: (dark ? "dark" : "light") + (vibrant ? ", vibrant" : ", standard"),
                    dark: dark,
                    vibrant: vibrant
                });
            }
        }
        return rows;
    }

    function test_fabColors(data: var) {
        const fab = createTemporaryObject(fabComponent, testCase, {
            colors: data.vibrant ? FloatingToolbarFloatingActionButton.Vibrant : FloatingToolbarFloatingActionButton.Standard
        }) as FloatingToolbarFloatingActionButton;
        verify(fab);
        fab.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        const scheme = fab.Theme.colorScheme;
        verify(sameColor(fab.backgroundColor, data.vibrant ? scheme.tertiaryContainer : scheme.primaryContainer));
        verify(sameColor(fab.foregroundColor, data.vibrant ? scheme.onTertiaryContainer : scheme.onPrimaryContainer));
        verify(sameColor(fabContainer(fab).color, fab.backgroundColor));
        verify(sameColor((fab.iconItem as Icon).color, fab.foregroundColor));
        compare(fab.implicitWidth, 56);
        compare(fab.implicitHeight, 56);
        compare(fabContainer(fab).radius, 16);
        compare(fab.iconItem.width, 24);
        compare(placeIn(fab.iconItem, fab).x, 16);
        compare(placeIn(fab.iconItem, fab).y, 16);
        // a size that the toolbar gives: the container is the whole button, the icon in its
        // middle (Modifier.fillMaxSize, :851, 898)
        fab.width = 80;
        fab.height = 80;
        compare(fabContainer(fab).width, 80);
        compare(fabContainer(fab).height, 80);
        compare(placeIn(fab.iconItem, fab).x, 28);
        // and in the pixels
        const image = grabImage(fab);
        verify(sameColor(image.pixel(40, 6), fab.backgroundColor));
        // Vibrant and Standard are the toolbar's values
        compare(FloatingToolbarFloatingActionButton.Vibrant, HorizontalFloatingToolbar.Vibrant);
    }

    // Beside a toolbar the button has the colors that go with the toolbar's, unless an app
    // gives it its own: standard beside standard, vibrant beside vibrant (:1120-1122,
    // 1137-1139), as drawn
    function test_fabFollowsTheToolbar_data(): list<var> {
        return [
            {
                tag: "standard",
                colors: HorizontalFloatingToolbar.Standard
            },
            {
                tag: "vibrant",
                colors: HorizontalFloatingToolbar.Vibrant
            }
        ];
    }

    function test_fabFollowsTheToolbar(data: var) {
        const bar = createHorizontal({
            colors: data.colors
        });
        const scheme = bar.Theme.colorScheme;
        const vibrant = data.colors === HorizontalFloatingToolbar.Vibrant;
        const expected = vibrant ? scheme.tertiaryContainer : scheme.primaryContainer;
        compare(bar.fab.colors, data.colors);
        const image = grabImage(bar);
        // in the button, beside its icon
        verify(sameColor(image.pixel(bar.fab.x + 6, bar.fab.y + 28), expected));
        // and the toolbar
        verify(sameColor(image.pixel(40, 14), vibrant ? scheme.primaryContainer : scheme.surfaceContainer));
        // a set of its own holds
        bar.fab.colors = FloatingToolbarFloatingActionButton.Standard;
        bar.colors = HorizontalFloatingToolbar.Vibrant;
        verify(sameColor(bar.fab.backgroundColor, scheme.primaryContainer));
    }

    // The elevation: Level2, 3, and Level3, 6, under the mouse (:855-861, 902-908;
    // tokens/ElevationTokens.kt:30-34)
    function test_fabElevation() {
        const fab = createTemporaryObject(fabComponent, testCase, {
            x: 100,
            y: 100
        }) as FloatingToolbarFloatingActionButton;
        verify(fab);
        compare(fabContainer(fab).elevation, 3);
        mouseMove(fab, 28, 28);
        tryVerify(() => testCase.fabContainer(fab).elevation === 6);
        mousePress(fab, 28, 28);
        compare(fabContainer(fab).elevation, 3);
        mouseRelease(fab, 28, 28);
        mouseMove(testCase, 5, 5);
        tryVerify(() => testCase.fabContainer(fab).elevation === 3);
        // With the focus of the keyboard: 3 (focusedElevation, :859, 906). Under the mouse as
        // well it is 6 here in either order, as with the style's FloatingActionButton, where
        // the origin takes the elevation of the interaction that came last
        // (FloatingActionButton.kt:1322-1347)
        fab.forceActiveFocus(Qt.TabFocusReason);
        compare(fabContainer(fab).elevation, 3);
        mouseMove(fab, 28, 28);
        tryVerify(() => testCase.fabContainer(fab).elevation === 6);
        mouseMove(testCase, 5, 5);
        tryVerify(() => testCase.fabContainer(fab).elevation === 3);
    }

    function test_fabClicks() {
        const bar = createHorizontal();
        mouseClick(bar.fab);
        compare(bar.clicks, 1);
        bar.fab.forceActiveFocus(Qt.TabFocusReason);
        keyClick(Qt.Key_Space);
        compare(bar.clicks, 2);
        keyClick(Qt.Key_Return);
        compare(bar.clicks, 3);
    }

    // The Tab key goes through the content and then to the button, which the origin
    // composes after its toolbar (:1586-1618), at either side
    function test_tabOrder_data(): list<var> {
        return [
            {
                tag: "end",
                position: HorizontalFloatingToolbar.End
            },
            {
                tag: "start",
                position: HorizontalFloatingToolbar.Start
            }
        ];
    }

    function test_tabOrder(data: var) {
        const bar = createHorizontal({
            floatingActionButtonPosition: data.position
        });
        bar.edit.forceActiveFocus(Qt.TabFocusReason);
        verify(bar.edit.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(bar.fab.activeFocus);
        keyClick(Qt.Key_Backtab);
        verify(bar.edit.activeFocus);
    }

    // The content that a collapsed toolbar does not show never keeps the focus: it goes to
    // the button
    function test_focusLeavesTheContent() {
        const bar = createHorizontal();
        bar.edit.forceActiveFocus(Qt.TabFocusReason);
        verify(bar.edit.activeFocus);
        bar.expanded = false;
        tryVerify(() => testCase.rests(bar));
        verify(!bar.contentItem.visible);
        verify(!bar.edit.activeFocus);
        verify(bar.fab.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(!bar.edit.activeFocus);
        bar.expanded = true;
        tryVerify(() => testCase.rests(bar));
        verify(bar.contentItem.visible);
        verify(bar.c1.visible);
    }

    // A button that is taken away: the toolbar is one without a button again, with its
    // leading content, and the button is no child of it; another item may be the button
    function test_buttonComesAndGoes() {
        const bar = createHorizontal();
        const fab = bar.fab;
        bar.floatingActionButton = null;
        bar.forceLayout();
        compare(fab.parent, null);
        compare(bar.implicitHeight, 64);
        compare(bar.implicitWidth, 8 + 48 + 144 + 8);
        verify(bar.leadingItem.visible);
        compare(container(bar).x, 0);
        compare(container(bar).width, 208);
        compare(bar.containerElevation, 0);
        const other = createTemporaryObject(boxComponent, testCase) as Rectangle;
        bar.floatingActionButton = other;
        bar.forceLayout();
        compare(other.parent, bar);
        compare(bar.implicitWidth, 224);
        compare(other.width, 56);
        compare(other.x, 168);
        verify(!bar.leadingItem.visible);
    }

    // A child that an app hides, and one that comes, while the toolbar is expanded
    function test_children() {
        const bar = createHorizontal();
        bar.c1.visible = false;
        bar.forceLayout();
        compare(bar.implicitWidth, 112 + 8 + 56);
        compare(container(bar).width, 112);
        bar.expanded = false;
        tryVerify(() => testCase.rests(bar));
        bar.expanded = true;
        tryVerify(() => testCase.rests(bar));
        verify(!bar.c1.visible);
        verify(bar.c3.visible);
        bar.c1.visible = true;
        const more = createTemporaryObject(boxComponent, bar.c1.parent, {
            width: 30
        }) as Rectangle;
        verify(more);
        bar.forceLayout();
        compare(bar.implicitWidth, 190 + 8 + 56);
        compare(container(bar).width, 190);
        compare(bar.fab.x, 198);
    }

    component FromABinding: HorizontalFloatingToolbar {
        property bool no: false
        property alias fab: fab

        expanded: no

        floatingActionButton: FloatingToolbarFloatingActionButton {
            id: fab

            icon.name: "add"
            text: "Add"
        }

        Box {}
    }

    Component {
        id: bindingComponent

        FromABinding {}
    }

    SignalSpy {
        id: buttonSpy

        signalName: "floatingActionButtonChanged"
    }

    // A toolbar whose expanded is bound to what is false: collapsed in everything it tells
    function test_collapsedByABinding() {
        const bar = createTemporaryObject(bindingComponent, testCase) as FromABinding;
        verify(bar);
        verify(!bar.expanded);
        compare(bar.expandedProgress, 0);
        compare(bar.containerElevation, 0);
        compare(container(bar).elevation, 0);
        compare(bar.fab.width, 80);
    }

    // A button that is destroyed: the toolbar is one without a button, as when it is set to
    // none
    function test_buttonDestroyed() {
        const bar = createHorizontal();
        buttonSpy.target = bar;
        buttonSpy.clear();
        verify(!bar.leadingItem.visible);
        bar.fab.destroy();
        tryVerify(() => testCase.hasNoButton(bar));
        compare(buttonSpy.count, 1);
        buttonSpy.target = null;
        bar.forceLayout();
        compare(bar.implicitHeight, 64);
        compare(bar.implicitWidth, 8 + 48 + 144 + 8);
        verify(bar.leadingItem.visible);
        compare(bar.containerElevation, 0);
        compare(placeIn(bar.c1, bar).y, 8);
        // and one that is destroyed beside a collapsed toolbar: the content is there again
        const collapsed = createHorizontal({
            expanded: false
        });
        verify(!collapsed.contentItem.visible);
        collapsed.fab.destroy();
        tryVerify(() => testCase.hasNoButton(collapsed));
        verify(collapsed.contentItem.visible);
        verify(collapsed.c1.visible);
    }

    function hasNoButton(bar: FloatingToolbarLayout): bool {
        return bar.floatingActionButton === null;
    }

    // A child that an app hides beside a collapsed toolbar: the toolbar cannot see it there,
    // and has its new length with the change that expands it
    function test_hiddenWhileCollapsed() {
        const bar = createHorizontal({
            expanded: false
        });
        bar.c1.visible = false;
        bar.expanded = true;
        compare(bar.implicitWidth, 112 + 8 + 56);
        tryVerify(() => testCase.rests(bar));
        compare(container(bar).width, 112);
        verify(!bar.c1.visible);
    }

    // The focus that leaves the content of a toolbar that collapses comes to a button that
    // expands it: the content is shown
    function test_reopenedByTheFocusThatLeft() {
        const bar = createHorizontal();
        bar.edit.forceActiveFocus(Qt.TabFocusReason);
        bar.reopens = true;
        bar.expanded = false;
        tryVerify(() => testCase.rests(bar) && bar.expanded);
        verify(bar.contentItem.visible);
        compare(bar.expandedProgress, 1);
    }
}
