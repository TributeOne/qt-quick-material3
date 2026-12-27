// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// FloatingToolbarVerticalNestedScroll: when it asks a toolbar to collapse and to expand as a
// Flickable scrolls, against the origin's node (compose material3: FloatingToolbar.kt:931-947,
// 1013-1106, 1148).
TestCase {
    id: testCase

    width: 300
    height: 400
    visible: true
    when: windowShown
    name: "FloatingToolbarScroll"

    component Scene: Flickable {
        id: scene

        property alias scroll: scroll
        property int expands: 0
        property int collapses: 0
        // whether the scene follows what it is asked, as an app does
        property bool follows: true
        property bool expanded: true

        width: 300
        height: 300
        contentWidth: 300
        contentHeight: 2000

        FloatingToolbarVerticalNestedScroll {
            id: scroll

            flickable: scene
            expanded: scene.expanded
            onExpand: {
                ++scene.expands;
                if (scene.follows)
                    scene.expanded = true;
            }
            onCollapse: {
                ++scene.collapses;
                if (scene.follows)
                    scene.expanded = false;
            }
        }
    }

    Component {
        id: sceneComponent

        Scene {}
    }

    function createScene(properties: var): Scene {
        const item = createTemporaryObject(sceneComponent, testCase, properties ?? {}) as Scene;
        verify(item);
        return item;
    }

    // ScrollDistanceThreshold, 40 (:935-936, 1148)
    function test_defaults() {
        const scene = createScene();
        compare(scene.scroll.expandScrollDistanceThreshold, 40);
        compare(scene.scroll.collapseScrollDistanceThreshold, 40);
        compare(scene.scroll.reverseLayout, false);
        compare(scene.scroll.flickable, scene);
    }

    function test_thresholds_data(): list<var> {
        return [
            {
                tag: "default",
                collapse: 40,
                expand: 40
            },
            {
                tag: "short way to collapse",
                collapse: 10,
                expand: 40
            },
            {
                tag: "long way to expand",
                collapse: 40,
                expand: 100
            }
        ];
    }

    // An expanded toolbar is asked to collapse once the content has gone up by the collapse
    // threshold, and a collapsed one to expand once it has come down again by the expand
    // threshold, from where it turned (:1046-1062, 1098-1105)
    function test_thresholds(data: var) {
        const scene = createScene();
        scene.scroll.collapseScrollDistanceThreshold = data.collapse;
        scene.scroll.expandScrollDistanceThreshold = data.expand;
        scene.contentY = data.collapse - 1;
        compare(scene.collapses, 0);
        scene.contentY = data.collapse;
        compare(scene.collapses, 1);
        verify(!scene.expanded);
        compare(scene.expands, 0);
        // further up it is asked again with every step, as the origin calls onCollapse
        scene.contentY = 300;
        compare(scene.collapses, 2);
        scene.contentY = 500;
        compare(scene.collapses, 3);
        // back down, less than the threshold: nothing
        scene.contentY = 500 - data.expand + 1;
        compare(scene.expands, 0);
        scene.contentY = 500 - data.expand;
        compare(scene.expands, 1);
        verify(scene.expanded);
        compare(scene.collapses, 3);
        // and up again from there
        scene.contentY = 500 - data.expand + data.collapse - 1;
        compare(scene.collapses, 3);
        scene.contentY = 500 - data.expand + data.collapse;
        compare(scene.collapses, 4);
    }

    // The way is counted from where the direction turned: small steps to and fro below the
    // threshold ask for nothing
    function test_toAndFro() {
        const scene = createScene();
        for (let i = 0; i < 10; ++i) {
            scene.contentY = 30;
            scene.contentY = 0;
        }
        compare(scene.collapses, 0);
        // an expanded toolbar is asked to expand again by a step down past its threshold
        // (:1057-1059): the threshold lies behind it
        verify(scene.expands > 0);
    }

    // A collapsed toolbar at the start: scrolling up asks to collapse, as the origin's node
    // does whatever the state is (:1054-1056)
    function test_collapsedAtFirst() {
        const scene = createScene({
            expanded: false
        });
        scene.contentY = 100;
        scene.expands = 0;
        scene.collapses = 0;
        scene.contentY = 100 - 39;
        compare(scene.expands, 0);
        scene.contentY = 100 - 40;
        compare(scene.expands, 1);
    }

    // reverseLayout turns the direction round (:1026-1029, 1051)
    function test_reverseLayout() {
        const scene = createScene({
            contentY: 1000
        });
        scene.scroll.reverseLayout = true;
        scene.contentY = 1000 - 39;
        compare(scene.collapses, 0);
        scene.contentY = 1000 - 40;
        compare(scene.collapses, 1);
        scene.contentY = 1000 - 40 + 39;
        compare(scene.expands, 0);
        scene.contentY = 1000;
        compare(scene.expands, 1);
    }

    // An app that changes expanded itself: the way is counted anew from there (:1092-1095)
    function test_expandedSetByTheApp() {
        const scene = createScene();
        scene.follows = false;
        scene.contentY = 30;
        scene.expanded = false;
        scene.expanded = true;
        // 30 were scrolled before; the threshold is 40 from here
        scene.contentY = 30 + 39;
        compare(scene.collapses, 0);
        scene.contentY = 30 + 40;
        compare(scene.collapses, 1);
    }

    // An app that does not follow what it is asked: the node goes on by its own thresholds,
    // the one to expand after it asked to collapse and the one to collapse after it asked to
    // expand (:1054-1060)
    function test_notFollowed() {
        const scene = createScene();
        scene.follows = false;
        scene.scroll.collapseScrollDistanceThreshold = 10;
        scene.scroll.expandScrollDistanceThreshold = 100;
        scene.contentY = 10;
        compare(scene.collapses, 1);
        scene.contentY = 200;
        compare(scene.collapses, 2);
        scene.contentY = 101;
        compare(scene.expands, 0);
        scene.contentY = 100;
        compare(scene.expands, 1);
        scene.contentY = 109;
        compare(scene.collapses, 2);
        scene.contentY = 110;
        compare(scene.collapses, 3);
        verify(scene.expanded);
    }

    // What a Flickable shows beyond its ends, while it is dragged over them and comes back,
    // is no scrolling: the origin counts what the content consumed (:1046-1052)
    function test_beyondTheEnds() {
        const scene = createScene();
        scene.contentY = -80;
        scene.contentY = 0;
        compare(scene.expands, 0);
        compare(scene.collapses, 0);
        scene.contentY = 1700;
        const collapses = scene.collapses;
        scene.expands = 0;
        scene.contentY = 1800;
        scene.contentY = 1700;
        compare(scene.expands, 0);
        compare(scene.collapses, collapses);
    }

    // Without a Flickable, and with another one later
    function test_flickable() {
        const scene = createScene({
            contentY: 500
        });
        scene.scroll.flickable = null;
        scene.contentY = 900;
        compare(scene.collapses, 0);
        scene.scroll.flickable = scene;
        // where it stands is where the count begins
        scene.contentY = 939;
        compare(scene.collapses, 0);
        scene.contentY = 940;
        compare(scene.collapses, 1);
    }

    // A fling: the Flickable's own motion counts as a finger's does
    function test_fling() {
        const scene = createScene();
        scene.flick(0, -1500);
        tryVerify(() => testCase.settled(scene));
        verify(scene.contentY > 40);
        verify(scene.collapses >= 1);
        verify(!scene.expanded);
        compare(scene.expands, 0);
    }

    function settled(scene: Flickable): bool {
        return !scene.moving;
    }

    component Rows: ListView {
        id: list

        property alias scroll: scroll
        property int collapses: 0
        property int expands: 0
        property int rows: 50

        width: 300
        height: 300
        model: list.rows

        header: Item {
            width: 300
            height: 30
        }
        delegate: Item {
            width: 300
            height: 40
        }

        FloatingToolbarVerticalNestedScroll {
            id: scroll

            flickable: list
            onCollapse: ++list.collapses
            onExpand: ++list.expands
        }
    }

    Component {
        id: listComponent

        Rows {}
    }

    Component {
        id: plainItemComponent

        Item {}
    }

    SignalSpy {
        id: flickableSpy

        signalName: "flickableChanged"
    }

    // A ListView, whose content does not begin at 0, and whose model is set anew
    function test_listView() {
        const list = createTemporaryObject(listComponent, testCase) as Rows;
        verify(list);
        const start = list.contentY;
        compare(start, list.originY);
        verify(start !== 0);
        list.contentY = start + 39;
        compare(list.collapses, 0);
        list.contentY = start + 40;
        compare(list.collapses, 1);
        list.contentY = start + 400;
        list.model = 0;
        list.model = 50;
        list.forceLayout();
        list.contentY = list.originY;
        const collapses = list.collapses;
        list.contentY = list.originY + 45;
        verify(list.collapses > collapses);
    }

    // What is no Flickable is told, once, and followed by nothing
    function test_noFlickable() {
        const scene = createScene();
        const item = createTemporaryObject(plainItemComponent, testCase) as Item;
        ignoreWarning(new RegExp("flickable is no Flickable"));
        scene.scroll.flickable = item;
        scene.contentY = 500;
        compare(scene.collapses, 0);
    }

    // A Flickable that is destroyed: the property tells that it is none
    function test_flickableDestroyed() {
        const scene = createScene();
        const other = createTemporaryObject(sceneComponent, testCase) as Scene;
        scene.scroll.flickable = other;
        flickableSpy.target = scene.scroll;
        flickableSpy.clear();
        other.destroy();
        tryVerify(() => testCase.spied(flickableSpy));
        compare(scene.scroll.flickable, null);
        flickableSpy.target = null;
    }

    function spied(spy: SignalSpy): bool {
        return spy.count === 1;
    }
}
