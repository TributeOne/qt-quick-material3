// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The tooltips of disabled icon buttons in the rows of a ListView: the finger on such a
// button is watched in the view (TooltipWatchers.qml), and scrolling the view changes
// nothing in what watches a hidden one. A finger still reaches the rows, the view and the
// enabled buttons as without the tooltips, and a long press on a disabled button where it is
// now shows its tooltip.
//
// The window is 360 x 240. Rows: 48 high, the odd ones disabled, each with a 40 x 40 icon
// button at (8, 4). SwipeRows: swipeable rows whose reveal layouts, hidden while the row is
// closed, hold three buttons with tooltips. TileRows: tiles that are not interactive, each
// with a hidden button with a tooltip at the end.
TestCase {
    id: testCase

    name: "TooltipList"
    when: windowShown
    width: 360
    height: 240

    // A press in a real window is given up when another application becomes active
    // meanwhile (as in tst_tooltip.qml); offscreen it stays active
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function cleanup() {
        mouseMove(testCase, 359, 239);
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    component Rows: ListView {
        id: list

        property bool tips: true
        property int clicks: 0
        property int presses: 0

        width: 360
        height: 240
        model: 40
        cacheBuffer: 0
        Theme.brightness: Theme.Light
        Theme.platform: Theme.MacOS

        delegate: Item {
            id: row

            required property int index

            width: 360
            height: 48
            enabled: row.index % 2 === 0

            TapHandler {
                onPressedChanged: {
                    if (pressed)
                        ++list.presses;
                }
            }

            IconButton {
                x: 8
                y: 4
                icon.name: "settings"
                tooltip: list.tips ? "Row " + row.index : ""
                onClicked: ++list.clicks
            }
        }
    }

    component SwipeRows: ListView {
        width: 360
        height: 240
        model: 30
        cacheBuffer: 0
        Theme.brightness: Theme.Light
        Theme.platform: Theme.MacOS

        delegate: SwipeableListItem {
            id: swipeRow

            required property int index

            width: 360
            swipeableItem: ListTile {
                title: "Track " + swipeRow.index
            }
            startRevealLayout: ListItemRevealLayout {
                IconButton {
                    objectName: "play"
                    implicitWidth: 64
                    icon.name: "play_arrow"
                    tooltip: "Play"
                }
                IconButton {
                    implicitWidth: 64
                    icon.name: "queue_music"
                    tooltip: "Queue"
                }
            }
            endRevealLayout: ListItemRevealLayout {
                IconButton {
                    implicitWidth: 64
                    icon.name: "delete"
                    tooltip: "Remove"
                }
            }
        }
    }

    component TileRows: ListView {
        width: 360
        height: 240
        model: 30
        cacheBuffer: 0
        Theme.brightness: Theme.Light
        Theme.platform: Theme.MacOS

        delegate: ListTile {
            id: tile

            required property int index

            width: 360
            interactive: false
            title: "Track " + tile.index
            trailing: IconButton {
                objectName: "more"
                visible: false
                icon.name: "more_vert"
                tooltip: "More"
            }
        }
    }

    // Rows in a frame that can be disabled, as a page is while another one covers it
    component FramedRows: Item {
        id: framed

        property bool covered: false
        readonly property Rows list: rows

        width: 360
        height: 240

        Item {
            anchors.fill: parent
            enabled: !framed.covered

            Rows {
                id: rows
            }
        }
    }

    // A list of a kind and the button with a tooltip in its row 3
    function createList(kind: string): var {
        const component = kind === "swipe" ? swipeRowsComponent : kind === "tile" ? tileRowsComponent : rowsComponent;
        const list = createTemporaryObject(component, testCase.parent) as ListView;
        verify(list);
        list.forceLayout();
        const row = list.itemAtIndex(3);
        verify(row);
        const button = kind === "swipe" ? named(row, "play") : kind === "tile" ? named(row, "more") : row.children[0];
        verify(button, "the button");
        return {
            "list": list,
            "row": row,
            "button": button
        };
    }

    function named(item: Item, name: string): Item {
        if (item.objectName === name)
            return item;
        for (const child of item.children) {
            const found = named(child, name);
            if (found)
                return found;
        }
        return null;
    }

    function createRows(tips: bool): Rows {
        const list = createTemporaryObject(rowsComponent, testCase.parent, {
            "tips": tips
        }) as Rows;
        verify(list);
        list.forceLayout();
        return list;
    }

    function buttonOf(list: Rows, index: int): IconButton {
        const row = list.itemAtIndex(index);
        verify(row, "row " + index);
        return row.children[0] as IconButton;
    }

    // What holds the tooltip of an item, among its data
    function holderOf(item: Item): AttachedTooltip {
        for (let i = 0; i < item.data.length; ++i) {
            if (item.data[i] instanceof AttachedTooltip)
                return item.data[i] as AttachedTooltip;
        }
        return null;
    }

    function shown(holder: AttachedTooltip): bool {
        return holder.tooltip?.visible ?? false;
    }

    // The center of an item in the list
    function centerIn(list: Item, item: Item): point {
        return item.mapToItem(list, item.width / 2, item.height / 2);
    }

    // Counts the change signals of the watchers and of the geometry of their touch item
    function countChanges(watchers: TooltipWatchers): var {
        const counter = {
            "names": [],
            "stops": []
        };
        const follow = (object, name, label) => {
            const changed = object[name + "Changed"];
            if (typeof changed !== "function" || typeof changed.connect !== "function")
                return;
            const note = () => counter.names.push(label);
            changed.connect(note);
            counter.stops.push(() => changed.disconnect(note));
        };
        for (const name in watchers)
            follow(watchers, name, name);
        for (const name of ["x", "y", "width", "height", "parent", "visible"])
            follow(watchers.touchArea, name, "touchArea." + name);
        return counter;
    }

    // Scrolling the list moves hidden buttons and nothing that watches them: the buttons of a
    // closed swipeable row and the hidden button of a tile that is not interactive, in a
    // disabled row, so that they are watched in the view. A shown disabled button is followed
    // as the list moves.
    function test_scrollChangesNoWatcher_data(): list<var> {
        return [
            {
                "tag": "closed swipeable row",
                "kind": "swipe"
            },
            {
                "tag": "tile not interactive",
                "kind": "tile"
            }
        ];
    }

    function test_scrollChangesNoWatcher(data: var) {
        const made = createList(data.kind);
        const list = made.list;
        made.row.enabled = false;
        verify(!made.button.visible, "hidden");
        const holder = holderOf(made.button);
        const watchers = holder.watchers;
        verify(watchers);
        compare(watchers.touchHost, list, "watched in the view");
        compare(watchers.touchArea.parent, list);
        const counter = countChanges(watchers);
        for (let y = 5; y <= 50; y += 5) {
            list.contentY = y;
            list.forceLayout();
            wait(0);
        }
        // a finger that drags the view by an enabled row
        const touch = touchEvent(list);
        touch.press(0, list, 200, 200).commit();
        testCase.skipIfActivationLost();
        for (let y = 190; y >= 120; y -= 10) {
            wait(20);
            touch.move(0, list, 200, y).commit();
        }
        touch.release(0, list, 200, 120).commit();
        tryVerify(() => !list.moving, 3000);
        verify(list.contentY > 60, "contentY " + list.contentY);
        compare(list.itemAtIndex(3), made.row, "the row is still there");
        for (const stop of counter.stops)
            stop();
        compare(counter.names.length, 0, "changes: " + counter.names.join(", "));
    }

    // The button of an enabled row in a frame that is disabled for a while: meanwhile it is
    // watched in the frame, through the view, and followed as the list moves. Enabled
    // again it is watched in itself and nothing follows it any more: Qt goes on waking a
    // binding for every x and y it has once read, and the list moves on every frame of a
    // scroll.
    function test_enabledAgainNothingFollows() {
        const framed = createTemporaryObject(framedRowsComponent, testCase.parent) as FramedRows;
        verify(framed);
        const list = framed.list;
        list.forceLayout();
        const button = buttonOf(list, 2);
        const watchers = holderOf(button).watchers;
        verify(watchers);
        compare(watchers.touchHost, button, "watched in itself");
        compare(watchers.following, false, "nothing to follow");
        compare(watchers.touchRect, Qt.rect(0, 0, 40, 40));

        framed.covered = true;
        compare(watchers.touchHost, framed, "watched in the frame");
        compare(watchers.touchArea.parent, framed);
        compare(watchers.following, true, "followed through the view");
        compare(watchers.touchRect, Qt.rect(8, 100, 40, 40));
        list.contentY = 20;
        list.forceLayout();
        compare(watchers.touchRect, Qt.rect(8, 80, 40, 40), "follows the list");

        framed.covered = false;
        compare(watchers.touchHost, button, "watched in itself again");
        compare(watchers.touchArea.parent, button);
        compare(watchers.following, false, "followed no more");
        compare(watchers.followed, null, "what followed is gone");
        compare(watchers.touchRect, Qt.rect(0, 0, 40, 40));
        const counter = countChanges(watchers);
        for (let y = 25; y <= 60; y += 5) {
            list.contentY = y;
            list.forceLayout();
            wait(0);
        }
        for (const stop of counter.stops)
            stop();
        compare(counter.names.length, 0, "changes: " + counter.names.join(", "));

        // covered once more, it is followed from where it is now
        framed.covered = true;
        compare(watchers.following, true);
        compare(watchers.touchRect, Qt.rect(8, 40, 40, 40));
        list.contentY = 70;
        list.forceLayout();
        compare(watchers.touchRect, Qt.rect(8, 30, 40, 40));
    }

    // After a scroll, a long press shows the tooltip where its disabled button is now and
    // not where it was
    function test_longPressAfterScroll() {
        const list = createRows(true);
        const button = buttonOf(list, 3);
        const holder = holderOf(button);
        const before = centerIn(list, button);
        list.contentY = 100;
        list.forceLayout();
        wait(0);
        compare(buttonOf(list, 3), button, "the same row");
        const now = centerIn(list, button);
        compare(now.y, before.y - 100);

        const touch = touchEvent(list);
        touch.press(0, list, before.x, before.y).commit();
        testCase.skipIfActivationLost();
        wait(800);
        verify(!shown(holder), "not where it was");
        touch.release(0, list, before.x, before.y).commit();
        wait(50);

        touch.press(0, list, now.x, now.y).commit();
        tryVerify(() => holder.tooltip?.opened ?? false, 1500, "where it is now");
        touch.release(0, list, now.x, now.y).commit();
        holder.tooltip.close();
        tryCompare(holder.tooltip, "visible", false);
    }

    // A swipeable row that opens and a hidden button that is shown, after the list scrolled
    // while it was hidden: a long press on the button where it is now shows its tooltip, one
    // where it was before the scroll does not
    function test_longPressOnAButtonThatComes_data(): list<var> {
        return [
            {
                "tag": "swipeable row opened",
                "kind": "swipe",
                "disabled": false
            },
            {
                "tag": "button shown",
                "kind": "tile",
                "disabled": false
            },
            {
                "tag": "button shown in a disabled tile",
                "kind": "tile",
                "disabled": true
            }
        ];
    }

    function test_longPressOnAButtonThatComes(data: var) {
        const made = createList(data.kind);
        const list = made.list;
        if (data.disabled)
            made.row.enabled = false;
        verify(!made.button.visible, "hidden while the list scrolls");
        const rowBefore = made.row.mapToItem(list, 0, 0);
        const scrolled = 30;
        for (let y = 5; y <= scrolled; y += 5) {
            list.contentY = y;
            list.forceLayout();
            wait(0);
        }
        compare(made.row.mapToItem(list, 0, 0).y, rowBefore.y - scrolled);
        if (data.kind === "swipe") {
            const row = made.row as SwipeableListItem;
            row.setSwipeState(SwipeableListItem.Open, row.startRevealLayout, false);
            tryCompare(row, "swipeState", SwipeableListItem.Open);
        } else {
            made.button.visible = true;
        }
        wait(50);
        verify(made.button.visible && made.button.width > 0, "the button is there");
        const holder = holderOf(made.button);
        compare(holder.watchers.touchHost, data.disabled ? list : made.button);
        const center = centerIn(list, made.button);
        // where the button was before the scroll
        const before = Qt.point(center.x, center.y + scrolled);
        const touch = touchEvent(list);
        touch.press(0, list, before.x, before.y).commit();
        testCase.skipIfActivationLost();
        wait(700);
        verify(!(holder.tooltip?.visible ?? false), "not where it was");
        touch.release(0, list, before.x, before.y).commit();
        wait(50);
        touch.press(0, list, center.x, center.y).commit();
        tryVerify(() => holder.tooltip?.opened ?? false, 1500);
        touch.release(0, list, center.x, center.y).commit();
        holder.tooltip.close();
        tryCompare(holder.tooltip, "visible", false);
    }

    // With a touch item over the view for every disabled button, a tap on an enabled
    // button still clicks it, by a finger and by the mouse
    function test_enabledButtonClicks() {
        const list = createRows(true);
        const center = centerIn(list, buttonOf(list, 2));
        const touch = touchEvent(list);
        touch.press(0, list, center.x, center.y).commit();
        testCase.skipIfActivationLost();
        touch.release(0, list, center.x, center.y).commit();
        tryCompare(list, "clicks", 1);
        mouseClick(list, center.x, center.y);
        tryCompare(list, "clicks", 2);
        const row = list.itemAtIndex(2);
        const presses = list.presses;
        mouseClick(list, 200, centerIn(list, row).y);
        tryCompare(list, "presses", presses + 1, 1000, "the enabled row itself");
    }

    // A drag that begins on a disabled button scrolls the view and shows no tooltip
    function test_dragFromADisabledButton() {
        const list = createRows(true);
        const button = buttonOf(list, 3);
        const holder = holderOf(button);
        const center = centerIn(list, button);
        const touch = touchEvent(list);
        touch.press(0, list, center.x, center.y).commit();
        testCase.skipIfActivationLost();
        for (let y = center.y - 10; y >= center.y - 80; y -= 10) {
            wait(20);
            touch.move(0, list, center.x, y).commit();
        }
        tryVerify(() => list.contentY > 20, 1000, "contentY " + list.contentY);
        wait(600);
        verify(!shown(holder));
        touch.release(0, list, center.x, center.y - 80).commit();
        verify(!shown(holder));
    }

    // A short tap on a disabled button does nothing: no tooltip, no click, no row
    function test_tapOnADisabledButton() {
        const list = createRows(true);
        const holder = holderOf(buttonOf(list, 1));
        const center = centerIn(list, buttonOf(list, 1));
        const presses = list.presses;
        const touch = touchEvent(list);
        touch.press(0, list, center.x, center.y).commit();
        testCase.skipIfActivationLost();
        wait(100);
        touch.release(0, list, center.x, center.y).commit();
        wait(700);
        verify(!shown(holder), "no tooltip");
        compare(list.clicks, 0);
        compare(list.presses, presses);
        compare(list.contentY, 0);
    }

    // The mouse over a disabled button shows its tooltip
    function test_hoverOnADisabledButton() {
        const list = createRows(true);
        const holder = holderOf(buttonOf(list, 1));
        const center = centerIn(list, buttonOf(list, 1));
        mouseMove(list, 300, 200);
        mouseMove(list, center.x, center.y);
        tryVerify(() => holder.tooltip?.opened ?? false, 1000);
        mouseMove(list, 300, 200);
        tryCompare(holder.tooltip, "visible", false);
    }

    // A disabled button goes while a finger is held on it, by a scroll that takes its row
    // away or with the view's rows: nothing warns, and the next press finds no dead target
    function test_targetGoesUnderAHeldFinger_data(): list<var> {
        return [
            {
                "tag": "scrolled away",
                "model": false
            },
            {
                "tag": "rows removed",
                "model": true
            }
        ];
    }

    function test_targetGoesUnderAHeldFinger(data: var) {
        failOnWarning(/.?/);
        const list = createRows(true);
        const button = buttonOf(list, 1);
        const center = centerIn(list, button);
        const touch = touchEvent(list);
        touch.press(0, list, center.x, center.y).commit();
        testCase.skipIfActivationLost();
        wait(100);
        if (data.model) {
            list.model = 0;
        } else {
            list.contentY = 1000;
            list.forceLayout();
        }
        tryVerify(() => list.itemAtIndex(1) === null, 1000);
        wait(0);
        touch.move(0, list, center.x + 2, center.y).commit();
        touch.release(0, list, center.x + 2, center.y).commit();
        wait(600);
        touch.press(0, list, center.x, center.y).commit();
        wait(100);
        touch.release(0, list, center.x, center.y).commit();
        mouseMove(list, center.x, center.y);
        mouseClick(list, center.x, center.y);
        wait(50);
    }

    Component {
        id: rowsComponent

        Rows {}
    }

    Component {
        id: framedRowsComponent

        FramedRows {}
    }

    Component {
        id: swipeRowsComponent

        SwipeRows {}
    }

    Component {
        id: tileRowsComponent

        TileRows {}
    }
}
