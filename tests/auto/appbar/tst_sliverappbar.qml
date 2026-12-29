// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// SliverAppBar (app_bar.dart, generated/app_bar_defaults_m3.g.dart): its heights and where it
// stands while its list scrolls, by the source's rules (flutter 3.47.9:
// rendering/sliver_persistent_header.dart), the title under the toolbar, the fill under scroll,
// the top margin of the list, drags on the bar, the insets and the mirrored layout. What moves
// in time: tst_sliverappbarmotion.cpp.
TestCase {
    id: testCase

    width: 400
    height: 600
    visible: true
    when: windowShown
    name: "SliverAppBar"

    component Stage: Item {
        id: stage

        property alias list: list
        property alias bar: bar

        width: 360
        height: 500

        Theme.brightness: Theme.Light
        Theme.platform: Theme.Android

        ListView {
            id: list

            anchors.fill: parent
            model: 60
            delegate: Item {
                width: 360
                height: 50
            }
        }

        SliverAppBar {
            id: bar

            title: "Title"
            scrollTarget: list
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    Component {
        id: loneComponent

        SliverAppBar {
            width: 360
            title: "Title"
        }
    }

    Component {
        id: loaderComponent

        Loader {
            sourceComponent: loneComponent
        }
    }

    Component {
        id: buttonComponent

        IconButton {
            icon.name: "search"
        }
    }

    Component {
        id: spaceComponent

        Item {}
    }

    Component {
        id: flexibleComponent

        FlexibleSpaceBar {
            title: "Album"
        }
    }

    Component {
        id: listComponent

        ListView {
            width: 360
            height: 500
            model: 60
            delegate: spaceComponent
            contentHeight: 3000
        }
    }

    Component {
        id: settingsComponent

        FlexibleSpaceBarSettings {}
    }

    Component {
        id: areaComponent

        MouseArea {
            property int clicks: 0

            width: 360
            height: 50
            hoverEnabled: true
            onClicked: ++clicks
        }
    }

    Component {
        id: countedComponent

        Counted {}
    }

    Component {
        id: headerComponent

        SliverPersistentHeader {
            minExtent: 56
            maxExtent: 56
            floating: true
        }
    }

    // What a SliverPersistentHeader reads of a Flickable
    component Counted: Item {
        property real contentY: 0
        property real originY: 0
        property real contentHeight: 3000
        property real topMargin: 0
        property real bottomMargin: 0
        property bool movingVertically: false
        property bool dragging: false

        width: 360
        height: 500
    }

    Component {
        id: overlayComponent

        MouseArea {
            property int presses: 0

            x: 340
            width: 20
            height: 500
            onPressed: ++presses
        }
    }

    // rows that are not as high as each other, so that a ListView counts its content anew on the
    // way back (originY)
    Component {
        id: unevenComponent

        Item {
            required property int index

            width: 360
            height: 20 + index * 37 % 90
        }
    }

    // a list that begins 100 below the upper edge, below something that takes presses
    component Below: Item {
        id: below

        property alias stage: belowStage
        property int presses: 0

        width: 360
        height: 600

        Rectangle {
            width: 360
            height: 100
            color: "#00ff00"

            MouseArea {
                anchors.fill: parent
                onPressed: ++below.presses
            }
        }

        Stage {
            id: belowStage

            y: 100
        }
    }

    Component {
        id: belowComponent

        Below {}
    }

    function init() {
        failOnWarning(/Binding loop|TypeError|ReferenceError/);
    }

    function createStage(properties: var): Stage {
        const stage = createTemporaryObject(stageComponent, testCase) as Stage;
        verify(stage);
        for (const name in properties ?? {})
            stage.bar[name] = properties[name];
        return stage;
    }

    // Puts the list where so much of it is scrolled away: below 0 it is pulled over its start
    function scrollTo(stage: Stage, offset: real) {
        stage.list.contentY = stage.list.originY - stage.list.topMargin + offset;
    }

    function offsetOf(stage: Stage): real {
        return stage.list.contentY - stage.list.originY + stage.list.topMargin;
    }

    // ABD:64-65, 85-86, AB:1625, 1619, 1696, 1773
    function test_defaults_data(): list<var> {
        return [
            {
                tag: "small",
                variant: SliverAppBar.Small,
                toolbar: 56,
                collapsed: 56,
                expanded: 56,
                pinned: false
            },
            {
                tag: "medium",
                variant: SliverAppBar.Medium,
                toolbar: 64,
                collapsed: 64,
                expanded: 112,
                pinned: true
            },
            {
                tag: "large",
                variant: SliverAppBar.Large,
                toolbar: 64,
                collapsed: 64,
                expanded: 152,
                pinned: true
            }
        ];
    }

    function test_defaults(data: var) {
        const stage = createStage({
            variant: data.variant
        });
        const bar = stage.bar;
        compare(bar.toolbarHeight, data.toolbar);
        compare(bar.collapsedHeight, data.collapsed);
        compare(bar.expandedHeight, data.expanded);
        compare(bar.pinned, data.pinned);
        compare(bar.floating, false);
        compare(bar.snap, false);
        compare(bar.stretch, false);
        compare(bar.stretchTriggerOffset, 100);
        compare(bar.height, data.expanded);
        compare(bar.width, 360);
        compare(bar.y, 0);
        // the list begins below the expanded bar, at its start
        compare(stage.list.topMargin, data.expanded);
        compare(offsetOf(stage), 0);
        // the toolbar is at the top with its height
        compare(bar.contentItem.y, 0);
        compare(bar.contentItem.height, data.toolbar);
    }

    // Where a bar is at an offset: its place, its height and whether content is under it
    // (PH:386-448, 650-689, 811-835, AB:1394-1395). The list is scrolled by the app
    function test_places_data(): list<var> {
        return [
            {
                tag: "large, on its way",
                bar: {
                    variant: SliverAppBar.Large
                },
                offset: 40,
                y: 0,
                height: 112,
                under: false
            },
            {
                tag: "large, collapsed",
                bar: {
                    variant: SliverAppBar.Large
                },
                offset: 88,
                y: 0,
                height: 64,
                under: false
            },
            {
                tag: "large, content under it",
                bar: {
                    variant: SliverAppBar.Large
                },
                offset: 89,
                y: 0,
                height: 64,
                under: true
            },
            {
                tag: "large, pulled over",
                bar: {
                    variant: SliverAppBar.Large
                },
                offset: -30,
                y: 0,
                height: 152,
                under: false
            },
            {
                tag: "large, stretched",
                bar: {
                    variant: SliverAppBar.Large,
                    stretch: true
                },
                offset: -30,
                y: 0,
                height: 182,
                under: false
            },
            {
                tag: "small, going",
                bar: {},
                offset: 20,
                y: -20,
                height: 56,
                under: false
            },
            {
                tag: "small, gone",
                bar: {},
                offset: 300,
                y: -56,
                height: 56,
                under: false
            },
            {
                tag: "small, expanded, gets lower first",
                bar: {
                    expandedHeight: 200
                },
                offset: 100,
                y: 0,
                height: 100,
                under: false
            },
            {
                tag: "small, expanded, then goes",
                bar: {
                    expandedHeight: 200
                },
                offset: 160,
                y: -16,
                height: 56,
                under: false
            },
            {
                tag: "small, pinned",
                bar: {
                    pinned: true
                },
                offset: 1,
                y: 0,
                height: 56,
                under: true
            },
            {
                tag: "expandedHeight below collapsedHeight",
                bar: {
                    variant: SliverAppBar.Medium,
                    expandedHeight: 20
                },
                offset: 0,
                y: 0,
                height: 64,
                under: false
            },
            {
                tag: "collapsedHeight",
                bar: {
                    variant: SliverAppBar.Large,
                    collapsedHeight: 100
                },
                offset: 400,
                y: 0,
                height: 100,
                under: true
            }
        ];
    }

    function test_places(data: var) {
        const stage = createStage(data.bar);
        scrollTo(stage, data.offset);
        compare(stage.bar.y, data.y);
        compare(stage.bar.height, data.height);
        compare(stage.bar.scrolledUnder, data.under);
        compare(stage.bar.contentItem.y, 0);
        compare(stage.bar.contentItem.height, stage.bar.toolbarHeight);
        scrollTo(stage, 0);
        compare(stage.bar.y, 0);
        compare(stage.bar.scrolledUnder, false);
    }

    // PH:650-689: back as soon as the user scrolls back, not when the app moves the list
    function test_floating() {
        const stage = createStage({
            floating: true
        });
        const bar = stage.bar;
        bar.scrolling = true;
        scrollTo(stage, 300);
        compare(bar.y, -56);
        scrollTo(stage, 290);
        compare(bar.y, -46);
        compare(bar.scrolledUnder, true);
        scrollTo(stage, 200);
        compare(bar.y, 0);
        compare(bar.scrolledUnder, true);
        // down again, from where it is
        scrollTo(stage, 220);
        compare(bar.y, -20);
        scrollTo(stage, 400);
        compare(bar.y, -56);
        // the app moves the list: the bar stays away until the start
        bar.scrolling = false;
        scrollTo(stage, 100);
        compare(bar.y, -56);
        scrollTo(stage, 30);
        compare(bar.y, -30);
        scrollTo(stage, 0);
        compare(bar.y, 0);
        compare(bar.scrolledUnder, false);
    }

    // Floating and pinned it gets higher again over the content (PH:811-835)
    function test_floatingAndPinned() {
        const stage = createStage({
            variant: SliverAppBar.Large,
            floating: true
        });
        const bar = stage.bar;
        bar.scrolling = true;
        scrollTo(stage, 500);
        compare(bar.height, 64);
        compare(bar.y, 0);
        // the way back begins at the whole extent of the bar: the first 64 are the toolbar's
        scrollTo(stage, 436);
        compare(bar.height, 64);
        scrollTo(stage, 400);
        compare(bar.height, 100);
        compare(bar.scrolledUnder, true);
        scrollTo(stage, 300);
        compare(bar.height, 152);
        compare(bar.y, 0);
    }

    // onStretchTrigger (PH:255-261)
    function test_stretchTriggered() {
        const stage = createStage({
            variant: SliverAppBar.Medium,
            stretch: true
        });
        let count = 0;
        stage.bar.stretchTriggered.connect(() => ++count);
        scrollTo(stage, -99);
        compare(count, 0);
        scrollTo(stage, -110);
        compare(count, 1);
        scrollTo(stage, -140);
        compare(count, 1);
        scrollTo(stage, -20);
        scrollTo(stage, -100);
        compare(count, 2);
        stage.bar.stretch = false;
        scrollTo(stage, 0);
        scrollTo(stage, -140);
        compare(count, 2);
    }

    // The place of the list stays when the bar gets another height, and an app that takes the
    // list away has it back as it was
    function test_marginOfTheList() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        scrollTo(stage, 400);
        stage.bar.expandedHeight = 252;
        compare(stage.list.topMargin, 252);
        compare(offsetOf(stage), 400);
        compare(stage.bar.parent.parent, stage.list);
        stage.bar.scrollTarget = null;
        compare(stage.list.topMargin, 0);
        compare(stage.list.contentY, 400);
        compare(stage.bar.parent, stage);
        compare(stage.bar.height, 252);
        compare(stage.bar.scrolledUnder, false);
        stage.bar.scrollTarget = stage.list;
        compare(stage.list.topMargin, 252);
        compare(offsetOf(stage), 400);
        compare(stage.bar.height, 64);
        compare(stage.bar.scrolledUnder, true);
    }

    // What Reveal brings into view comes to stand below the part of the bar that stays, as in the
    // source, which counts that and no more, whatever of the bar shows at the moment (PH:441, 831,
    // flutter: rendering/sliver.dart:654, rendering/viewport.dart:1193-1216, 1905-1916)
    function test_revealed_data(): list<var> {
        return [
            {
                tag: "small",
                bar: {},
                covered: 0
            },
            {
                tag: "small, pinned",
                bar: {
                    pinned: true
                },
                covered: 56
            },
            {
                tag: "floating",
                bar: {
                    floating: true
                },
                covered: 0
            },
            {
                tag: "floating, snap",
                bar: {
                    floating: true,
                    snap: true
                },
                covered: 0
            },
            {
                tag: "medium",
                bar: {
                    variant: SliverAppBar.Medium
                },
                covered: 64
            },
            {
                tag: "large",
                bar: {
                    variant: SliverAppBar.Large
                },
                covered: 64
            },
            {
                tag: "large, floating",
                bar: {
                    variant: SliverAppBar.Large,
                    floating: true
                },
                covered: 64
            },
            {
                tag: "large, not pinned",
                bar: {
                    variant: SliverAppBar.Large,
                    pinned: false
                },
                covered: 0
            }
        ];
    }

    function test_revealed(data: var) {
        const stage = createStage(data.bar);
        scrollTo(stage, 1000);
        const at = stage.list.contentY;
        // from above the view
        compare(Reveal.offset(stage.list, 300, 340), 300 - data.covered);
        // it shows right below that part, and nothing moves
        compare(Reveal.offset(stage.list, at + data.covered, at + data.covered + 40), at);
    }

    // A large bar on its way, 108 high: what shows below it stays where it is
    function test_revealedOnTheWay() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        scrollTo(stage, 44);
        compare(stage.bar.height, 108);
        compare(stage.list.contentY, -108);
        compare(Reveal.offset(stage.list, 10, 34), -108);
    }

    // A list no higher than the expanded bar, as above a keyboard: what stays of the bar counts
    function test_revealedInALowList() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        stage.height = 150;
        scrollTo(stage, 1000);
        compare(Reveal.offset(stage.list, 300, 340), 236);
        // nothing would show below the bar: as without one
        stage.height = 60;
        compare(Reveal.offset(stage.list, 300, 340), 300);
    }

    // A bar that floats counts by what of it is pinned, on its way in and out and whole
    // (PH:588-595, 831)
    function test_revealedWhileItFloats_data(): list<var> {
        return [
            {
                tag: "small",
                variant: SliverAppBar.Small,
                covered: 0,
                extents: [0, 26, 56, 36]
            },
            {
                tag: "large",
                variant: SliverAppBar.Large,
                covered: 64,
                extents: [64, 122, 152, 132]
            }
        ];
    }

    function test_revealedWhileItFloats(data: var) {
        const stage = createStage({
            variant: data.variant,
            floating: true
        });
        stage.bar.scrolling = true;
        // away, coming, whole, going
        const offsets = [1000, 1000 - data.extents[1], 700, 720];
        for (let i = 0; i < 4; ++i) {
            scrollTo(stage, offsets[i]);
            compare(stage.bar.height + stage.bar.y, data.extents[i]);
            compare(Reveal.offset(stage.list, 300, 340), 300 - data.covered);
        }
    }

    // Another collapsedHeight, and a bar that is pinned or no longer
    function test_revealedAfterAChange() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        scrollTo(stage, 1000);
        stage.bar.collapsedHeight = 80;
        compare(Reveal.offset(stage.list, 300, 340), 220);
        stage.bar.pinned = false;
        compare(Reveal.offset(stage.list, 300, 340), 300);
        stage.bar.pinned = true;
        compare(Reveal.offset(stage.list, 300, 340), 220);
    }

    // The list has its own margin back, which counts again, and the next list has the bar
    function test_revealedInAnotherList() {
        const stage = createStage({
            variant: SliverAppBar.Large,
            scrollTarget: null
        });
        const other = createStage({
            scrollTarget: null
        });
        stage.list.topMargin = 30;
        stage.list.contentY = 1000;
        other.list.contentY = 1000;
        compare(Reveal.offset(stage.list, 300, 340), 270);
        stage.bar.scrollTarget = stage.list;
        compare(Reveal.offset(stage.list, 300, 340), 236);
        stage.bar.scrollTarget = other.list;
        compare(Reveal.offset(stage.list, 300, 340), 270);
        compare(Reveal.offset(other.list, 300, 340), 236);
        stage.bar.scrollTarget = null;
        compare(Reveal.offset(other.list, 300, 340), 300);
        // the bar itself goes
        const bar = loneComponent.createObject(stage, {
            variant: SliverAppBar.Large,
            scrollTarget: other.list
        }) as SliverAppBar;
        compare(Reveal.offset(other.list, 300, 340), 236);
        bar.destroy();
        tryCompare(other.list, "topMargin", 0);
        compare(Reveal.offset(other.list, 300, 340), 300);
    }

    // A Loader drops the bar and the list stays
    function test_revealedAfterADroppedBar() {
        const stage = createStage({
            scrollTarget: null
        });
        const loader = createTemporaryObject(loaderComponent, stage) as Loader;
        const bar = loader.item as SliverAppBar;
        bar.variant = SliverAppBar.Large;
        bar.scrollTarget = stage.list;
        scrollTo(stage, 1000);
        compare(Reveal.offset(stage.list, 300, 340), 236);
        loader.active = false;
        tryCompare(stage.list, "topMargin", 0);
        compare(Reveal.offset(stage.list, 300, 340), 300);
    }

    function test_revealedAfterADestroyedList() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        const list = listComponent.createObject(stage) as ListView;
        stage.bar.scrollTarget = list;
        list.destroy();
        tryCompare(stage.bar, "scrollTarget", null);
        stage.list.contentY = 1000;
        compare(Reveal.offset(stage.list, 300, 340), 300);
        stage.bar.scrollTarget = stage.list;
        compare(Reveal.offset(stage.list, 300, 340), 236);
    }

    // Two bars at one list, as while a Loader exchanges them: that of the one that came last
    // counts, also when the earlier one changes, and when it goes that of the one that stays, as
    // it is by now
    function test_revealedWithTwoBars_data(): list<var> {
        const rows = [];
        for (const laterFirst of [true, false]) {
            const goes = laterFirst ? "the later one goes" : "the earlier one goes";
            rows.push({
                tag: goes,
                change: {},
                laterFirst: laterFirst,
                stays: laterFirst ? 236 : 220
            }, {
                tag: "expandedHeight, " + goes,
                change: {
                    expandedHeight: 252
                },
                laterFirst: laterFirst,
                stays: laterFirst ? 236 : 220
            }, {
                tag: "collapsedHeight, " + goes,
                change: {
                    collapsedHeight: 180
                },
                laterFirst: laterFirst,
                stays: laterFirst ? 120 : 220
            }, {
                tag: "pinned, " + goes,
                change: {
                    pinned: false
                },
                laterFirst: laterFirst,
                stays: laterFirst ? 300 : 220
            });
        }
        return rows;
    }

    function test_revealedWithTwoBars(data: var) {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        scrollTo(stage, 1000);
        const next = createTemporaryObject(loneComponent, stage, {
            variant: SliverAppBar.Medium,
            collapsedHeight: 80
        }) as SliverAppBar;
        next.scrollTarget = stage.list;
        compare(Reveal.offset(stage.list, 300, 340), 220);
        for (const name in data.change)
            stage.bar[name] = data.change[name];
        compare(Reveal.offset(stage.list, 300, 340), 220);
        (data.laterFirst ? next : stage.bar).scrollTarget = null;
        compare(Reveal.offset(stage.list, 300, 340), data.stays);
        (data.laterFirst ? stage.bar : next).scrollTarget = null;
        compare(Reveal.offset(stage.list, 300, 340), 300);
    }

    // What the bar tells Reveal is no name that an app can use
    function test_revealedByNoName() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        compare(stage.list["_material3_coveredHeight"], undefined);
        compare(Reveal["setCovered"], undefined);
        compare(Reveal["resetCovered"], undefined);
    }

    // The bar lies over the content and under what else lies on the Flickable
    function test_overTheContent() {
        const stage = createStage();
        const order = Array.from(stage.list.children);
        compare(order.indexOf(stage.bar.parent), order.indexOf(stage.list.contentItem) + 1);
    }

    // What is out over the edge of the list is not seen and takes no presses (PH:313, flutter:
    // widgets/scroll_view.dart:129), without a clip of the list
    function test_cutAtTheList() {
        const below = createTemporaryObject(belowComponent, testCase) as Below;
        const stage = below.stage;
        compare(stage.list.clip, false);
        const green = Qt.color("#00ff00");
        const above = () => {
            const image = grabImage(below);
            for (const y of [45, 70, 99])
                compare(image.pixel(180, y), green);
        };
        above();
        for (const offset of [20, 50, 56, 300]) {
            scrollTo(stage, offset);
            above();
            const before = below.presses;
            for (const y of [50, 85, 97])
                mouseClick(below, 180, y);
            compare(below.presses, before + 3, offset);
            compare(stage.bar.visible, offset < 56);
        }
        // the part in the list is there
        scrollTo(stage, 20);
        compare(stage.bar.visible, true);
        compare(grabImage(below).pixel(180, 110), stage.bar.background.color);
        compare(stage.bar.parent.clip, true);
        scrollTo(stage, 0);
        compare(stage.bar.parent.clip, false);
        // pulled beyond either edge
        stage.list.contentY -= 40;
        compare(stage.bar.y, 0);
        compare(stage.bar.visible, true);
        compare(stage.bar.parent.clip, false);
        stage.list.contentY = stage.list.originY + stage.list.contentHeight - stage.list.height + 40;
        compare(stage.bar.visible, false);
        scrollTo(stage, 0);
        compare(stage.bar.visible, true);
        // and a bar that is higher than the list ends with it
        stage.width = 200;
        compare(stage.bar.parent.width, 200);
        compare(stage.bar.width, 200);
        stage.width = 360;
        stage.height = 100;
        stage.bar.expandedHeight = 200;
        compare(stage.bar.parent.clip, true);
        compare(stage.bar.parent.height, 100);
    }

    // Beside the bar the item it lies in is not there: presses, the pointer and the wheel are the
    // rows'. What the app lays on the list, as its scroll bar, is above it
    function test_besideTheBar() {
        const stage = createStage({
            pinned: true
        });
        stage.list.delegate = areaComponent;
        stage.list.model = 40;
        tryVerify(() => stage.list.itemAtIndex(1) !== null);
        const row = stage.list.itemAtIndex(1) as MouseArea;
        const y = row.mapToItem(stage, 0, 0).y + 10;
        verify(y > 56);
        mouseMove(stage, 100, y);
        tryCompare(row, "containsMouse", true);
        mouseClick(stage, 100, y);
        compare(row.clicks, 1);
        mouseWheel(stage, 100, y, 0, -120);
        tryVerify(() => offsetOf(stage) > 0);
        const overlay = createTemporaryObject(overlayComponent, stage.list) as MouseArea;
        const order = Array.from(stage.list.children);
        verify(order.indexOf(overlay) > order.indexOf(stage.bar.parent));
        verify(overlay.z >= stage.bar.parent.z);
        // a Flickable that moves takes every press on it (Qt 6.11.3: qquickflickable.cpp:3102)
        tryCompare(stage.list, "moving", false);
        mouseClick(stage, 355, 20);
        compare(overlay.presses, 1);
    }

    // The steps of a list that counts its content anew meanwhile are the bar's all the same
    function test_originOfTheList() {
        const stage = createStage({
            floating: true
        });
        const list = stage.list;
        list.model = 400;
        list.delegate = unevenComponent;
        list.positionViewAtIndex(300, ListView.Beginning);
        stage.bar.scrolling = true;
        list.contentY += 60;
        compare(stage.bar.y, -56);
        let changes = 0;
        list.originYChanged.connect(() => ++changes);
        // back and forth by 3, below the height of the bar, over many rows
        for (let round = 0; round < 60; ++round) {
            for (let i = 1; i <= 15; ++i) {
                list.contentY -= 3;
                fuzzyCompare(stage.bar.y, -56 + 3 * i, 1e-6, "back " + round + " " + i);
            }
            for (let i = 1; i <= 15; ++i) {
                list.contentY += 3;
                fuzzyCompare(stage.bar.y, -11 - 3 * i, 1e-6, "away " + round + " " + i);
            }
            // away as a whole, and further back in the list
            stage.bar.scrolling = false;
            list.contentY -= 200;
            compare(stage.bar.y, -56);
            stage.bar.scrolling = true;
        }
        verify(changes > 3, changes);
    }

    // The content is counted from elsewhere while the bar is away: it stays away, and shows as much
    // as the source's when less than its height is left above (PH:654-683). Without a list, whose
    // count is its own
    function test_countedBack() {
        const list = createTemporaryObject(countedComponent, testCase) as Counted;
        const header = createTemporaryObject(headerComponent, testCase, {
            scrollTarget: list,
            header: createTemporaryObject(spaceComponent, testCase)
        }) as SliverPersistentHeader;
        compare(list.topMargin, 56);
        list.contentY = 944;
        compare(header.position, -56);
        list.originY = 400;
        compare(list.contentY, 944);
        compare(header.position, -56);
        list.originY = 970;
        compare(header.position, -30);
        header.scrollTarget = null;
    }

    // A content that is shorter than the list has nothing to scroll
    function test_shortList() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        stage.list.model = 2;
        compare(offsetOf(stage), 0);
        const touch = touchEvent(stage);
        touch.press(0, stage, 180, 400).commit();
        for (let y = 380; y >= 200; y -= 20) {
            touch.move(0, stage, 180, y).commit();
            wait(20);
        }
        touch.release(0, stage, 180, 200).commit();
        tryCompare(stage.list, "movingVertically", false);
        fuzzyCompare(offsetOf(stage), 0, 1e-6);
        compare(stage.bar.height, 152);
        compare(stage.bar.scrolledUnder, false);
    }

    // The bar is where the list is when its rows go and come
    function test_modelChanges() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        scrollTo(stage, 1000);
        compare(stage.bar.height, 64);
        stage.list.model = 3;
        tryVerify(() => offsetOf(stage) < 1e-6);
        compare(stage.bar.height, 152);
        compare(stage.bar.scrolledUnder, false);
        stage.list.model = 60;
        scrollTo(stage, 400);
        compare(stage.bar.height, 64);
        compare(stage.bar.scrolledUnder, true);
        stage.list.model = 0;
        tryVerify(() => offsetOf(stage) < 1e-6);
        compare(stage.bar.height, 152);
    }

    // A list that goes before its bar leaves it where the app has put it
    function test_destroyedList() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        const bar = stage.bar;
        const list = listComponent.createObject(stage) as ListView;
        bar.scrollTarget = list;
        list.contentY = 400;
        compare(bar.height, 64);
        compare(bar.parent.parent, list);
        list.destroy();
        tryCompare(bar, "scrollTarget", null);
        compare(bar.parent, stage);
        compare(bar.visible, true);
        compare(bar.height, 152);
        compare(bar.scrolledUnder, false);
    }

    function test_swappedList() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        const other = createStage({
            scrollTarget: null
        });
        scrollTo(stage, 400);
        other.list.contentY = 30;
        stage.bar.scrollTarget = other.list;
        compare(stage.list.topMargin, 0);
        compare(stage.list.contentY, 400);
        compare(stage.bar.parent.parent, other.list);
        compare(other.list.topMargin, 152);
        compare(offsetOf(other), 30);
        compare(stage.bar.height, 122);
        // the first one is no longer heard
        stage.list.contentY = 1000;
        compare(stage.bar.height, 122);
        compare(Array.from(stage.list.children).length, 1);
    }

    // A new bar comes to the list before the old one goes, as when a Loader exchanges them: the
    // margin stays the new one's, and the list has its own back when that goes too
    function test_anotherBar() {
        // it is no other than a bar that sets the margin
        failOnWarning(/the topMargin of the scrollTarget/);
        const stage = createStage();
        scrollTo(stage, 100);
        const next = createTemporaryObject(loneComponent, stage, {
            toolbarHeight: 80
        }) as SliverAppBar;
        next.scrollTarget = stage.list;
        compare(stage.list.topMargin, 80);
        compare(offsetOf(stage), 100);
        stage.bar.scrollTarget = null;
        compare(stage.list.topMargin, 80);
        compare(offsetOf(stage), 100);
        next.scrollTarget = null;
        compare(stage.list.topMargin, 0);
        compare(stage.list.contentY, 100);
    }

    // The later bar goes first: the one that stays has its margin again, with the height it has by
    // now
    function test_laterBarGoesFirst() {
        failOnWarning(/the topMargin of the scrollTarget/);
        const stage = createStage();
        scrollTo(stage, 100);
        const next = createTemporaryObject(loneComponent, stage, {
            toolbarHeight: 80
        }) as SliverAppBar;
        next.scrollTarget = stage.list;
        stage.bar.toolbarHeight = 72;
        next.scrollTarget = null;
        compare(stage.list.topMargin, 72);
        compare(offsetOf(stage), 100);
        stage.bar.scrollTarget = null;
        compare(stage.list.topMargin, 0);
        compare(stage.list.contentY, 100);
    }

    // Of two bars the one that came last holds the list: what the earlier one changes meanwhile
    // changes nothing there, also not once that has gone. When the later one goes instead, the
    // earlier one counts as it is by now
    function test_earlierBarChanges_data(): list<var> {
        const rows = [];
        for (const laterFirst of [true, false]) {
            const goes = laterFirst ? ", the later one goes" : ", the earlier one goes";
            rows.push({
                tag: "expandedHeight" + goes,
                name: "expandedHeight",
                value: 252,
                laterFirst: laterFirst,
                margin: laterFirst ? 252 : 112
            }, {
                tag: "collapsedHeight" + goes,
                name: "collapsedHeight",
                value: 180,
                laterFirst: laterFirst,
                margin: laterFirst ? 180 : 112
            }, {
                tag: "pinned" + goes,
                name: "pinned",
                value: false,
                laterFirst: laterFirst,
                margin: laterFirst ? 152 : 112
            });
        }
        return rows;
    }

    function test_earlierBarChanges(data: var) {
        failOnWarning(/the topMargin of the scrollTarget/);
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        scrollTo(stage, 1000);
        const next = createTemporaryObject(loneComponent, stage, {
            variant: SliverAppBar.Medium
        }) as SliverAppBar;
        next.scrollTarget = stage.list;
        stage.bar[data.name] = data.value;
        compare(stage.list.topMargin, 112);
        compare(offsetOf(stage), 1000);
        (data.laterFirst ? next : stage.bar).scrollTarget = null;
        compare(stage.list.topMargin, data.margin);
        compare(offsetOf(stage), 1000);
        (data.laterFirst ? stage.bar : next).scrollTarget = null;
        compare(stage.list.topMargin, 0);
        compare(stage.list.contentY, 1000);
    }

    // A bar that the app has put elsewhere stays there when it leaves its list
    function test_takenElsewhere() {
        const stage = createStage();
        stage.bar.parent = testCase;
        stage.bar.scrollTarget = null;
        compare(stage.bar.parent, testCase);
        compare(stage.list.topMargin, 0);
    }

    function test_takenToNothing() {
        const stage = createStage();
        stage.bar.parent = null;
        stage.bar.scrollTarget = null;
        compare(stage.bar.parent, null);
        compare(stage.list.topMargin, 0);
    }

    // A flexible space that an app takes away goes on with its own size, by its own binding, and
    // one that another bar has by then keeps that one's
    function test_flexibleSpaceTakenOut() {
        const first = createStage({
            expandedHeight: 200
        });
        const second = createStage({
            expandedHeight: 300
        });
        const source = createTemporaryQmlObject("import QtQuick; Item { property real own: 33 }", testCase);
        const space = createTemporaryQmlObject("import QtQuick; import Material3; FlexibleSpaceBar { property Item source: null; width: source?.own ?? 0; height: 11 }", testCase);
        space.source = source;
        first.bar.flexibleSpace = space;
        compare(space.width, first.bar.width);
        compare(space.height, 200);
        first.bar.flexibleSpace = null;
        compare(space.parent, null);
        compare(space.width, 33);
        compare(space.height, 11);
        source.own = 44;
        compare(space.width, 44);
        first.bar.flexibleSpace = space;
        second.bar.flexibleSpace = space;
        first.bar.flexibleSpace = null;
        compare(space.parent.parent, second.bar);
        compare(space.width, second.bar.width);
        compare(space.height, 300);
    }

    // AB:1387-1400 with a toolbar of no height, 0 by 0
    function test_noToolbar() {
        const stage = createStage({
            toolbarHeight: 0,
            expandedHeight: 100
        });
        compare(stage.bar.settings.toolbarOpacity, 1);
        scrollTo(stage, 100);
        compare(stage.bar.settings.toolbarOpacity, 1);
        scrollTo(stage, 200);
        compare(stage.bar.settings.toolbarOpacity, 1);
    }

    // A FlexibleSpaceBar has the settings of the bar it is in, or the app's
    function test_movedFlexibleSpace() {
        const first = createStage({
            pinned: true,
            expandedHeight: 200
        });
        const second = createStage({
            pinned: true,
            expandedHeight: 300
        });
        const space = createTemporaryObject(flexibleComponent, testCase) as FlexibleSpaceBar;
        first.bar.flexibleSpace = space;
        compare(space.settings, first.bar.settings);
        first.bar.flexibleSpace = null;
        compare(space.settings, null);
        second.bar.flexibleSpace = space;
        compare(space.settings, second.bar.settings);
        // at once
        first.bar.flexibleSpace = space;
        second.bar.flexibleSpace = null;
        compare(space.settings, first.bar.settings);
        compare(space.maxExtent, 200);
        first.bar.flexibleSpace = null;
        const own = createTemporaryObject(settingsComponent, testCase) as FlexibleSpaceBarSettings;
        space.settings = own;
        first.bar.flexibleSpace = space;
        compare(space.settings, own);
        first.bar.flexibleSpace = null;
        compare(space.settings, own);
    }

    // A button that is taken out of a bar on its way away has its icon back
    function test_iconOutOfTheBar() {
        const stage = createStage();
        const action = createTemporaryObject(buttonComponent, testCase) as IconButton;
        const leading = createTemporaryObject(buttonComponent, testCase) as IconButton;
        stage.bar.actions = [action];
        stage.bar.leading = leading;
        scrollTo(stage, 42);
        compare(action.iconItem.opacity, 0);
        compare(leading.iconItem.opacity, 0);
        stage.bar.actions = [];
        stage.bar.leading = null;
        compare(action.iconItem.opacity, 1);
        compare(leading.iconItem.opacity, 1);
        scrollTo(stage, 28);
        compare(action.iconItem.opacity, 1);
        compare(leading.iconItem.opacity, 1);
    }

    function test_marginOfTheApp() {
        const stage = createStage();
        ignoreWarning(/the topMargin of the scrollTarget is the bar's/);
        stage.list.topMargin = 10;
        // told once
        stage.list.topMargin = 20;
    }

    // A drag that begins on the bar scrolls the list
    function test_dragOnTheBar() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        const touch = touchEvent(stage.bar);
        touch.press(0, stage.bar, 180, 140).commit();
        // the moves within a frame are one to the list, so each has its own
        for (let y = 130; y >= 40; y -= 10) {
            touch.move(0, stage, 180, y).commit();
            wait(20);
        }
        verify(offsetOf(stage) > 40, offsetOf(stage));
        fuzzyCompare(stage.bar.height, 152 - offsetOf(stage), 1e-6);
        touch.release(0, stage, 180, 40).commit();
    }

    // The title under the toolbar (ABD:71-74, 92-95, AB:2459-2479)
    function test_expandedTitle_data(): list<var> {
        return [
            {
                tag: "medium",
                variant: SliverAppBar.Medium,
                size: 24,
                line: 32,
                bottom: 20,
                expanded: 112
            },
            {
                tag: "large",
                variant: SliverAppBar.Large,
                size: 28,
                line: 36,
                bottom: 28,
                expanded: 152
            }
        ];
    }

    function test_expandedTitle(data: var) {
        const stage = createStage({
            variant: data.variant
        });
        const bar = stage.bar;
        const title = bar.expandedTitleItem as Text;
        verify(title);
        compare(title.text, "Title");
        compare(title.font.pixelSize, data.size);
        compare(title.height, data.line);
        compare(title.color, bar.foregroundColor);
        // less below it where it would not fit: 32 + 20 are 4 more than the 48 of Medium
        const room = data.expanded - 64;
        const below = data.bottom - Math.max(0, data.line + data.bottom - room);
        let at = title.mapToItem(bar, 0, 0);
        compare(at.x, 16);
        compare(at.y, data.expanded - below - data.line);
        // the one in the toolbar is not seen
        compare(bar.titleItem.opacity, 0);
        // it goes up with the lower edge and is cut at the toolbar
        scrollTo(stage, 20);
        at = title.mapToItem(bar, 0, 0);
        compare(at.y, data.expanded - 20 - below - data.line);
        compare(title.parent.mapToItem(bar, 0, 0).y, 64);
        compare(title.parent.clip, true);
        scrollTo(stage, 200);
        compare(bar.expandedTitleItem, null);
        tryCompare(bar.titleItem, "opacity", 1);
        // mirrored it is at the right
        scrollTo(stage, 0);
        bar.LayoutMirroring.enabled = true;
        at = title.mapToItem(bar, 0, 0);
        compare(at.x + title.width, 360 - 16);
    }

    // It wraps below 16 from both sides; what does not fit is cut
    function test_expandedTitleWraps() {
        const stage = createStage({
            variant: SliverAppBar.Large,
            title: "A title that is much longer than one line of the bar can hold in this size"
        });
        const title = stage.bar.expandedTitleItem as Text;
        verify(title.lineCount > 1);
        verify(title.width <= 360 - 32);
        // no room below it is left (AB:2469-2473)
        compare(title.y + title.height, title.parent.height);
    }

    function test_expandedTitleTextScale() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        stage.Theme.textScale = 2;
        const title = stage.bar.expandedTitleItem as Text;
        fuzzyCompare(title.font.pixelSize, 28 * 1.34, 0.51);
    }

    // A small bar, one with its own flexible space and one without a title have none
    function test_noExpandedTitle() {
        const stage = createStage();
        compare(stage.bar.expandedTitleItem, null);
        compare(stage.bar.titleItem.opacity, 1);
        stage.bar.variant = SliverAppBar.Large;
        verify(stage.bar.expandedTitleItem);
        const space = createTemporaryObject(spaceComponent, testCase) as Item;
        stage.bar.flexibleSpace = space;
        compare(stage.bar.expandedTitleItem, null);
        compare(space.width, 360);
        compare(space.height, 152);
        scrollTo(stage, 40);
        compare(space.height, 112);
        // behind the toolbar and over the fill
        verify(space.parent.z < stage.bar.contentItem.z);
        verify(space.parent.z > stage.bar.background.z);
        stage.bar.flexibleSpace = null;
        compare(space.parent, null);
        verify(stage.bar.expandedTitleItem);
    }

    // The fill (ABD:24-29, AB:954-970): medium and large as well
    function test_fill() {
        const stage = createStage({
            variant: SliverAppBar.Large
        });
        const scheme = stage.Theme.colorScheme;
        const fill = stage.bar.background as Rectangle;
        // with the tint of the elevation 3, as an AppBar's (tst_appbar.qml)
        const under = ElevationOverlay.applySurfaceTint(scheme.surfaceContainer, scheme.surfaceTint, 3);
        compare(fill.color, scheme.surface);
        scrollTo(stage, 300);
        compare(fill.color, under);
        scrollTo(stage, 0);
        compare(fill.color, scheme.surface);
        stage.bar.forceElevated = true;
        compare(stage.bar.scrolledUnder, true);
        compare(fill.color, under);
    }

    // A bar that goes fades its title and its icons (AB:1396-1400, 1012-1034): the curve
    // Interval(0.25, 1, fastOutSlowIn); a pinned one does not
    function test_toolbarOpacity() {
        const stage = createStage();
        const bar = stage.bar;
        bar.canPop = true;
        const action = createTemporaryObject(buttonComponent, testCase) as IconButton;
        bar.actions = [action];
        const back = bar.leadingItem as IconButton;
        compare(bar.titleItem.opacity, 1);
        compare(back.iconItem.opacity, 1);
        compare(action.iconItem.opacity, 1);
        // three quarters are left: the curve at 2/3
        scrollTo(stage, 14);
        fuzzyCompare(bar.settings.toolbarOpacity, 0.75, 1e-9);
        const seen = bar.titleItem.opacity;
        verify(seen > 0.85 && seen < 0.95, seen);
        compare(back.iconItem.opacity, seen);
        compare(action.iconItem.opacity, seen);
        // a quarter: nothing
        scrollTo(stage, 42);
        compare(bar.titleItem.opacity, 0);
        compare(action.iconItem.opacity, 0);
        bar.pinned = true;
        compare(bar.titleItem.opacity, 1);
        compare(action.iconItem.opacity, 1);
    }

    // SafeArea around the toolbar and above the extents (AB:1367-1371, 2127-2144)
    function test_safeArea() {
        const root = testCase.Window.contentItem;
        const stage = createTemporaryObject(stageComponent, root) as Stage;
        stage.bar.variant = SliverAppBar.Large;
        try {
            root.SafeArea.additionalMargins.top = 24;
            compare(stage.bar.topPadding, 24);
            compare(stage.bar.height, 176);
            compare(stage.list.topMargin, 176);
            compare(offsetOf(stage), 0);
            compare(stage.bar.contentItem.y, 24);
            scrollTo(stage, 88);
            compare(stage.bar.height, 88);
            compare(stage.bar.scrolledUnder, false);
            scrollTo(stage, 100);
            compare(stage.bar.height, 88);
            compare(stage.bar.scrolledUnder, true);
            // one that is set counts with the inset for a large bar and without it for a small
            // one (AB:2128-2130, 2157-2159)
            stage.bar.collapsedHeight = 100;
            compare(stage.bar.height, 100);
            stage.bar.variant = SliverAppBar.Small;
            stage.bar.pinned = true;
            compare(stage.bar.height, 124);
            stage.bar.primary = false;
            compare(stage.bar.height, 100);
        } finally {
            root.SafeArea.additionalMargins.top = 0;
        }
    }

    // Without a list it is an expanded bar where the app puts it
    function test_withoutAList() {
        const bar = createTemporaryObject(loneComponent, testCase, {
            variant: SliverAppBar.Medium,
            x: 10,
            y: 20
        }) as SliverAppBar;
        compare(bar.height, 112);
        compare(bar.x, 10);
        compare(bar.y, 20);
        compare(bar.scrolledUnder, false);
        verify(bar.expandedTitleItem);
    }
}
