// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// HorizontalFloatingToolbar and VerticalFloatingToolbar without a floating action button, at
// rest: the sizes, the places, the colors, the children and the keys, against the numbers of
// the origin (compose material3: FloatingToolbar.kt, tokens/FloatingToolbarTokens.kt). What
// moves is in tst_floatingtoolbarspring.cpp, the forms with a floating action button in
// tst_floatingtoolbarfab.qml.
TestCase {
    id: testCase

    width: 700
    height: 700
    visible: true
    when: windowShown
    name: "FloatingToolbar"

    component Box: Rectangle {
        width: 48
        height: 48
        color: "#808080"
    }

    component Horizontal: HorizontalFloatingToolbar {
        property alias l1: l1
        property alias l2: l2
        property alias t1: t1
        property alias c1: c1
        property alias c2: c2
        property alias c3: c3

        leadingContent: [
            Box {
                id: l1

                width: 40
            },
            Box {
                id: l2

                width: 60
            }
        ]
        trailingContent: [
            Box {
                id: t1

                width: 70
            }
        ]

        Box {
            id: c1
        }
        Box {
            id: c2
        }
        Box {
            id: c3
        }
    }

    component Vertical: VerticalFloatingToolbar {
        property alias l1: l1
        property alias l2: l2
        property alias t1: t1
        property alias c1: c1
        property alias c2: c2
        property alias c3: c3

        leadingContent: [
            Box {
                id: l1

                height: 40
            },
            Box {
                id: l2

                height: 60
            }
        ]
        trailingContent: [
            Box {
                id: t1

                height: 70
            }
        ]

        Box {
            id: c1
        }
        Box {
            id: c2
        }
        Box {
            id: c3
        }
    }

    component Buttons: HorizontalFloatingToolbar {
        id: buttons

        // whether the first button expands the toolbar when it gets the focus
        property bool reopens: false
        property alias lead: lead
        property alias first: first
        property alias second: second
        property alias trail: trail

        leadingContent: [
            IconButton {
                id: lead

                icon.name: "arrow_back"
                text: "Back"
            }
        ]
        trailingContent: [
            IconButton {
                id: trail

                icon.name: "more_vert"
                text: "More"
            }
        ]

        IconButton {
            id: first

            icon.name: "edit"
            text: "Edit"
            onActiveFocusChanged: {
                if (activeFocus && buttons.reopens)
                    buttons.expanded = true;
            }
        }
        IconButton {
            id: second

            icon.name: "share"
            text: "Share"
        }
    }

    component Repeated: HorizontalFloatingToolbar {
        id: repeated

        property alias repeater: repeater
        property int number: 3

        Repeater {
            id: repeater

            model: repeated.number

            Box {}
        }
        Box {
            width: 30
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
        id: buttonsComponent

        Buttons {}
    }

    Component {
        id: repeatedComponent

        Repeated {}
    }

    Component {
        id: plainComponent

        HorizontalFloatingToolbar {}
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

    function createButtons(properties: var): Buttons {
        const item = createTemporaryObject(buttonsComponent, testCase, properties ?? {}) as Buttons;
        verify(item);
        return item;
    }

    function rests(bar: FloatingToolbarLayout): bool {
        return !bar.moving;
    }

    function container(bar: FloatingToolbarLayout): FloatingToolbarContainer {
        return bar.background as FloatingToolbarContainer;
    }

    function placeIn(item: Item, bar: Item): point {
        return item.mapToItem(bar, 0, 0);
    }

    function sameColor(a: color, b: color): bool {
        return Qt.colorEqual(a, b);
    }

    function isIn(item: Item, ancestor: Item): bool {
        for (let at = item; at !== null; at = at.parent) {
            if (at === ancestor)
                return true;
        }
        return false;
    }

    function activeItem(): Item {
        return testCase.Window.window.activeFocusItem;
    }

    // ContainerHeight 64 (tokens/FloatingToolbarTokens.kt:30-31; FloatingToolbar.kt:634, 1507),
    // ContentPadding 8 on every side (:677-683; tokens:33-34, 39-40), the three contents one
    // after the other (:1513-1558), each row in the middle of the height (:1511)
    function test_horizontalExpanded() {
        const bar = createHorizontal({
            expanded: true
        });
        compare(bar.implicitWidth, 8 + 100 + 144 + 70 + 8);
        compare(bar.implicitHeight, 64);
        compare(bar.width, 330);
        compare(bar.height, 64);
        const places = [[bar.l1, 8], [bar.l2, 48], [bar.c1, 108], [bar.c2, 156], [bar.c3, 204], [bar.t1, 252]];
        for (const [item, x] of places) {
            compare(placeIn(item, bar).x, x);
            compare(placeIn(item, bar).y, 8);
        }
        verify(bar.leadingItem.visible);
        verify(bar.trailingItem.visible);
        compare(bar.leadingItem.width, 100);
        compare(bar.contentItem.width, 144);
        compare(bar.trailingItem.width, 70);
        verify(!bar.moving);
        // the container is the whole toolbar, in the full shape (:669-670, 1502-1508;
        // tokens:36-37)
        // without a floating action button, and so without a shadow (:640, 646)
        compare(bar.floatingActionButton, null);
        compare(bar.containerElevation, 0);
        compare(testCase.container(bar).shadow, null);
        compare(bar.background.x, 0);
        compare(bar.background.width, 330);
        compare(bar.background.height, 64);
        compare(testCase.container(bar).radius, 32);
    }

    // Collapsed: the leading and the trailing content are not there (:1515-1522, 1549-1557)
    function test_horizontalCollapsed() {
        const bar = createHorizontal({
            expanded: false
        });
        compare(bar.implicitWidth, 8 + 144 + 8);
        compare(bar.implicitHeight, 64);
        verify(!bar.leadingItem.visible);
        verify(!bar.trailingItem.visible);
        verify(!bar.l1.visible);
        compare(placeIn(bar.c1, bar).x, 8);
        compare(placeIn(bar.c3, bar).x, 104);
    }

    function test_verticalExpanded() {
        const bar = createVertical({
            expanded: true
        });
        compare(bar.implicitHeight, 8 + 100 + 144 + 70 + 8);
        compare(bar.implicitWidth, 64);
        const places = [[bar.l1, 8], [bar.l2, 48], [bar.c1, 108], [bar.c2, 156], [bar.c3, 204], [bar.t1, 252]];
        for (const [item, y] of places) {
            compare(placeIn(item, bar).y, y);
            compare(placeIn(item, bar).x, 8);
        }
        compare(testCase.container(bar).radius, 32);
        compare(bar.background.height, 330);
    }

    function test_verticalCollapsed() {
        const bar = createVertical({
            expanded: false
        });
        compare(bar.implicitHeight, 8 + 144 + 8);
        compare(bar.implicitWidth, 64);
        verify(!bar.leadingItem.visible);
        verify(!bar.trailingItem.visible);
    }

    // expanded is true unless an app says otherwise
    function test_defaults() {
        const bar = createTemporaryObject(plainComponent, testCase) as HorizontalFloatingToolbar;
        verify(bar);
        verify(bar.expanded);
        compare(bar.colors, HorizontalFloatingToolbar.Standard);
        // a toolbar without anything: the padding, and the least height (:1507)
        compare(bar.implicitWidth, 16);
        compare(bar.implicitHeight, 64);
        compare(bar.leadingItem, null);
        compare(bar.trailingItem, null);
    }

    // heightIn(min = 64) and widthIn(min = 64) (:1507, 1731): content that is lower than 48
    // stands in the middle, a higher one makes the toolbar higher
    function test_crossSize_data(): list<var> {
        return [
            {
                tag: "lower",
                side: 24,
                cross: 64,
                at: 20
            },
            {
                tag: "as the token",
                side: 48,
                cross: 64,
                at: 8
            },
            {
                tag: "higher",
                side: 56,
                cross: 72,
                at: 8
            }
        ];
    }

    function test_crossSize(data: var) {
        const bar = createHorizontal({
            expanded: true
        });
        for (const item of [bar.l1, bar.l2, bar.c1, bar.c2, bar.c3, bar.t1])
            item.height = data.side;
        bar.forceLayout();
        compare(bar.implicitHeight, data.cross);
        compare(placeIn(bar.c1, bar).y, data.at);
        compare(placeIn(bar.l1, bar).y, data.at);
        const column = createVertical({
            expanded: true
        });
        for (const item of [column.l1, column.l2, column.c1, column.c2, column.c3, column.t1])
            item.width = data.side;
        column.forceLayout();
        compare(column.implicitWidth, data.cross);
        compare(placeIn(column.c1, column).x, data.at);
    }

    // One child of a content that is lower than the others stands at the top of its row, one
    // of a column at its start: the origin's Row and Column of each content have their
    // default alignment (:1520, 1547, 1555, 1744, 1771, 1779)
    function test_aChildThatIsSmallerThanItsRow() {
        const bar = createHorizontal({
            expanded: true
        });
        bar.c2.height = 24;
        bar.forceLayout();
        compare(placeIn(bar.c1, bar).y, 8);
        compare(placeIn(bar.c2, bar).y, 8);
        const column = createVertical({
            expanded: true
        });
        column.c2.width = 24;
        column.forceLayout();
        compare(placeIn(column.c2, column).x, 8);
        column.LayoutMirroring.enabled = true;
        column.forceLayout();
        compare(placeIn(column.c2, column).x, 64 - 8 - 24);
    }

    // standardFloatingToolbarColors() and vibrantFloatingToolbarColors() (:1108-1142;
    // tokens:42-43, 60-61), with the content colors of contentColorFor
    function test_colors_data(): list<var> {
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

    function test_colors(data: var) {
        const bar = createHorizontal({
            colors: data.vibrant ? HorizontalFloatingToolbar.Vibrant : HorizontalFloatingToolbar.Standard
        });
        bar.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        const scheme = bar.Theme.colorScheme;
        compare(bar.Theme.dark, data.dark);
        verify(sameColor(bar.toolbarContainerColor, data.vibrant ? scheme.primaryContainer : scheme.surfaceContainer));
        verify(sameColor(bar.toolbarContentColor, data.vibrant ? scheme.onPrimaryContainer : scheme.onSurface));
        verify(sameColor(testCase.container(bar).color, bar.toolbarContainerColor));
        // and in the pixels of the container
        const image = grabImage(bar);
        verify(sameColor(image.pixel(4, 32), bar.toolbarContainerColor));
        // a color of an app's own
        bar.toolbarContainerColor = "#ff0000";
        verify(sameColor(testCase.container(bar).color, "#ff0000"));
        // the vertical one has the same
        const column = createVertical({
            colors: data.vibrant ? VerticalFloatingToolbar.Vibrant : VerticalFloatingToolbar.Standard
        });
        column.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        verify(sameColor(testCase.container(column).color, data.vibrant ? scheme.primaryContainer : scheme.surfaceContainer));
        verify(sameColor(column.toolbarContentColor, data.vibrant ? scheme.onPrimaryContainer : scheme.onSurface));
    }

    // In a mirrored layout the leading content is at the right and every row goes from the
    // right (the origin's Row); the vertical toolbar is the same but for the start of a column
    function test_mirrored() {
        const bar = createHorizontal({
            expanded: true
        });
        bar.LayoutMirroring.enabled = true;
        bar.forceLayout();
        compare(bar.implicitWidth, 330);
        const places = [[bar.l1, 8], [bar.l2, 48], [bar.c1, 108], [bar.c2, 156], [bar.c3, 204], [bar.t1, 252]];
        for (const [item, x] of places)
            compare(placeIn(item, bar).x, 330 - x - item.width);
        const column = createVertical({
            expanded: true
        });
        column.LayoutMirroring.enabled = true;
        column.forceLayout();
        compare(placeIn(column.l1, column).y, 8);
        compare(placeIn(column.t1, column).y, 252);
    }

    // A toolbar that is given more room than it needs has its contents in the middle
    // (Arrangement.Center, :1510, 1734), and the container is the whole of it
    function test_largerThanItsContent() {
        const bar = createHorizontal({
            expanded: false,
            width: 260,
            height: 80
        });
        compare(placeIn(bar.c1, bar).x, 58);
        compare(placeIn(bar.c1, bar).y, 16);
        compare(bar.background.width, 260);
        compare(bar.background.height, 80);
        compare(testCase.container(bar).radius, 40);
    }

    // visible stays the app's: a child that an app hides has no place, and one again when it
    // is shown; the toolbar never writes the visible of a child
    function test_aChildThatAnAppHides() {
        const bar = createHorizontal({
            expanded: true
        });
        bar.c2.visible = false;
        bar.l1.visible = false;
        bar.forceLayout();
        compare(bar.implicitWidth, 330 - 48 - 40);
        compare(placeIn(bar.l2, bar).x, 8);
        compare(placeIn(bar.c3, bar).x, 8 + 60 + 48);
        // collapsed and expanded again, it is still hidden, and the others still shown
        bar.expanded = false;
        tryVerify(() => testCase.rests(bar));
        verify(!bar.leadingItem.visible);
        bar.expanded = true;
        tryVerify(() => testCase.rests(bar));
        verify(!bar.l1.visible);
        verify(bar.l2.visible);
        verify(!bar.c2.visible);
        compare(bar.implicitWidth, 330 - 48 - 40);
        // hidden while the toolbar is collapsed, shown while it is: the app's word holds
        bar.expanded = false;
        tryVerify(() => testCase.rests(bar));
        bar.l1.visible = true;
        bar.l2.visible = false;
        bar.expanded = true;
        tryVerify(() => testCase.rests(bar));
        verify(bar.l1.visible);
        verify(!bar.l2.visible);
        compare(bar.leadingItem.width, 40);
        bar.c2.visible = true;
        bar.forceLayout();
        compare(bar.implicitWidth, 8 + 40 + 144 + 70 + 8);
    }

    // A Repeater makes children and is none itself
    function test_repeater() {
        const bar = createTemporaryObject(repeatedComponent, testCase) as Repeated;
        verify(bar);
        compare(bar.repeater.count, 3);
        compare(bar.implicitWidth, 16 + 3 * 48 + 30);
        compare(placeIn(bar.repeater.itemAt(0), bar).x, 8);
        compare(placeIn(bar.repeater.itemAt(2), bar).x, 104);
        bar.number = 5;
        bar.forceLayout();
        compare(bar.implicitWidth, 16 + 5 * 48 + 30);
        bar.number = 1;
        bar.forceLayout();
        compare(bar.implicitWidth, 16 + 48 + 30);
    }

    // A child that comes or goes while the toolbar is expanded: the toolbar has its new size
    // at once
    function test_aChildMoreAndOneLess() {
        const bar = createHorizontal({
            expanded: true
        });
        const more = createTemporaryObject(boxComponent, bar.c1.parent, {
            width: 30
        }) as Rectangle;
        verify(more);
        bar.forceLayout();
        compare(bar.implicitWidth, 360);
        compare(placeIn(more, bar).x, 252);
        compare(placeIn(bar.t1, bar).x, 282);
        const lead = createTemporaryObject(boxComponent, bar.l1.parent, {
            width: 20
        }) as Rectangle;
        verify(lead);
        bar.forceLayout();
        compare(bar.implicitWidth, 380);
        compare(bar.leadingItem.width, 120);
        verify(!bar.moving);
        more.parent = null;
        lead.parent = null;
        bar.forceLayout();
        compare(bar.implicitWidth, 330);
        compare(bar.leadingItem.width, 100);
    }

    // The Tab key goes through the leading content, the content and the trailing content, in
    // the order in which the origin places them
    function test_tabOrder() {
        const bar = createButtons({
            expanded: true
        });
        bar.lead.forceActiveFocus(Qt.TabFocusReason);
        verify(bar.lead.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(bar.first.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(bar.second.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(bar.trail.activeFocus);
        keyClick(Qt.Key_Backtab);
        verify(bar.second.activeFocus);
    }

    // What the toolbar hides never keeps the focus: it goes to the next item that the Tab
    // key would reach, and the Tab key never comes to what is hidden
    function test_focusLeavesWhatIsHidden_data(): list<var> {
        return [
            {
                tag: "leading",
                leading: true
            },
            {
                tag: "trailing",
                leading: false
            }
        ];
    }

    function test_focusLeavesWhatIsHidden(data: var) {
        const bar = createButtons({
            expanded: true
        });
        const button = data.leading ? bar.lead : bar.trail;
        button.forceActiveFocus(Qt.TabFocusReason);
        verify(button.activeFocus);
        bar.expanded = false;
        // on its way out it is still seen, and keeps the focus
        verify(button.activeFocus);
        tryVerify(() => testCase.rests(bar));
        verify(!bar.leadingItem.visible);
        verify(!button.activeFocus);
        verify(activeItem() !== null);
        verify(!isIn(activeItem(), bar.leadingItem));
        verify(!isIn(activeItem(), bar.trailingItem));
        verify(isIn(activeItem(), bar.contentItem));
        // and Tab stays in what is seen
        for (let i = 0; i < 4; ++i) {
            keyClick(Qt.Key_Tab);
            verify(!bar.lead.activeFocus);
            verify(!bar.trail.activeFocus);
        }
    }

    // Icon buttons of the style in a toolbar: 48 in each direction where the theme pads the
    // tap targets, as the origin's are (the default padding is for them, :672-676), so the
    // toolbar is 64; 40 where it does not, and then in the middle of the 64
    function test_iconButtons_data(): list<var> {
        return [
            {
                tag: "padded",
                target: Theme.Padded,
                side: 48,
                at: 8
            },
            {
                tag: "shrink wrap",
                target: Theme.ShrinkWrap,
                side: 40,
                at: 12
            }
        ];
    }

    function test_iconButtons(data: var) {
        const bar = createButtons({
            expanded: true
        });
        bar.Theme.tapTargetSize = data.target;
        bar.forceLayout();
        compare(bar.first.width, data.side);
        compare(bar.first.height, data.side);
        compare(bar.implicitWidth, 16 + 4 * data.side);
        compare(bar.implicitHeight, 64);
        compare(placeIn(bar.first, bar).y, data.at);
    }

    component Scoped: Item {
        property alias scope: scope
        property alias bar: bar
        property alias outside: outside

        FocusScope {
            id: scope

            width: 400
            height: 100

            Buttons {
                id: bar
            }
        }

        IconButton {
            id: outside

            y: 120
            icon.name: "add"
            text: "Add"
        }
    }

    Component {
        id: scopeComponent

        Scoped {}
    }

    SignalSpy {
        id: widthSpy

        signalName: "implicitWidthChanged"
    }

    // A content's list is the app's to read and to assign: an item that was destroyed is no
    // longer in it, and a list that is assigned replaces the content
    function test_contentLists() {
        const bar = createHorizontal({
            expanded: true
        });
        compare(bar.leadingContent.length, 2);
        compare(bar.leadingContent[0], bar.l1);
        bar.l1.destroy();
        tryVerify(() => testCase.leadingCount(bar) === 1);
        compare(bar.leadingContent[0], bar.l2);
        bar.forceLayout();
        compare(bar.leadingItem.width, 60);
        const first = createTemporaryObject(boxComponent, testCase, {
            width: 30
        }) as Rectangle;
        const second = createTemporaryObject(boxComponent, testCase, {
            width: 20
        }) as Rectangle;
        const before = bar.l2;
        bar.leadingContent = [first, second];
        bar.forceLayout();
        compare(bar.leadingContent.length, 2);
        compare(first.parent, bar.leadingItem.children[0]);
        verify(before.parent !== first.parent);
        compare(bar.leadingItem.width, 50);
        compare(bar.implicitWidth, 8 + 50 + 144 + 70 + 8);
        compare(placeIn(second, bar).x, 38);
        // the content, on the way of the others
        bar.expanded = false;
        verify(bar.moving);
        bar.content = [second];
        bar.forceLayout();
        compare(bar.contentItem.width, 20);
        tryVerify(() => testCase.rests(bar));
        compare(bar.implicitWidth, 8 + 20 + 8);
    }

    function leadingCount(bar: FloatingToolbarLayout): int {
        return bar.leadingContent.length;
    }

    // A handler that expands the toolbar when the focus comes to it, which it does when the
    // content that had it goes: the toolbar is expanded then, its content shown
    function test_reopenedByTheFocusThatLeft() {
        const bar = createButtons({
            expanded: true,
            reopens: true
        });
        bar.lead.forceActiveFocus(Qt.TabFocusReason);
        bar.expanded = false;
        tryVerify(() => testCase.rests(bar) && bar.first.activeFocus);
        tryVerify(() => testCase.rests(bar));
        verify(bar.expanded);
        verify(bar.leadingItem.visible);
        compare(bar.leadingItem.width, bar.lead.width);
        verify(bar.lead.visible);
    }

    // An item of a content that has the focus of a focus scope which is not the active one:
    // it does not keep it when its content goes, so that it does not get the keys when the
    // scope becomes active
    function test_focusOfAScopeLeavesWhatIsHidden() {
        const scene = createTemporaryObject(scopeComponent, testCase) as Scoped;
        verify(scene);
        const bar = scene.bar;
        scene.outside.forceActiveFocus(Qt.TabFocusReason);
        bar.trail.focus = true;
        verify(!bar.trail.activeFocus);
        verify(scene.outside.activeFocus);
        bar.expanded = false;
        tryVerify(() => testCase.rests(bar));
        verify(!bar.trailingItem.visible);
        verify(scene.outside.activeFocus);
        scene.scope.forceActiveFocus();
        verify(!bar.trail.activeFocus);
        verify(!bar.trail.focus);
    }

    // The toolbar's size does not step at the change: the boxes begin with no length
    function test_noStepAtTheChange() {
        const bar = createHorizontal({
            expanded: false
        });
        widthSpy.target = bar;
        widthSpy.clear();
        bar.expanded = true;
        verify(bar.moving);
        compare(widthSpy.count, 0);
        compare(bar.implicitWidth, 160);
        tryVerify(() => testCase.rests(bar));
        compare(bar.implicitWidth, 330);
        widthSpy.target = null;
    }

    // Another container at run time: it is sized, and the one before is let go
    function test_backgroundReplaced() {
        const bar = createHorizontal({
            expanded: true
        });
        const before = bar.background;
        const box = createTemporaryObject(boxComponent, testCase) as Rectangle;
        bar.background = box;
        compare(box.parent, bar);
        compare(before.parent, null);
        compare(box.width, 330);
        compare(box.height, 64);
        compare(box.x, 0);
        // behind the content
        verify(box.z < 0);
    }
}
