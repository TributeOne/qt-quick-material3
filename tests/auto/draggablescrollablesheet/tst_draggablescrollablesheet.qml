// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The DraggableScrollableSheet as the framework's widget of that name (flutter 3.47.9:
// widgets/draggable_scrollable_sheet.dart): its sizes and its layout, the drag of a finger
// and what a mouse does, the snap after a release, animateTo and jumpTo, what a press and a
// drag do to a sheet on its way and what the functions do to a drag, a room that changes, the
// initial size before and after a change, and a list inside that scrolls. The numbers of the snap are in tst_draggablesheetextent.cpp, two
// fingers on a touchpad in tst_draggablesheettouchpad.cpp.
//
// The room is the window, 400 x 800, in which the sheets are made (the test case is not
// visible): the size 0.5 is 400 px, the smallest size 0.25 is 200 px.
//
// Drags are given by a finger. The velocity comes from the times of the events
// (gesture/pointervelocity.h): a finger that rests for 100 ms before it lifts has none,
// moves of 10 px every 5 ms are fast.
TestCase {
    id: testCase

    name: "DraggableScrollableSheet"
    when: windowShown
    width: 400
    height: 800

    // A sheet as an app writes it: content as large as the sheet
    component Sheet: DraggableScrollableSheet {
        id: sheet

        property alias body: body
        property int taps: 0

        anchors.fill: parent

        Rectangle {
            id: body

            width: sheet.availableWidth
            height: sheet.availableHeight
            color: "steelblue"

            TapHandler {
                onTapped: ++sheet.taps
            }
        }
    }

    // A sheet whose content is a list
    component ListSheet: DraggableScrollableSheet {
        id: listSheet

        property alias list: list

        anchors.fill: parent

        ListView {
            id: list

            width: listSheet.availableWidth
            height: listSheet.availableHeight
            model: 40
            delegate: Item {
                required property int index

                width: ListView.view.width
                height: 48
            }
        }
    }

    // A room of its own, whose height a test changes, with a sheet that snaps between
    // 0.25, 0.5 and 1 in 400 ms
    component Room: Item {
        property alias sheet: roomSheet

        width: 400
        height: 800

        Sheet {
            id: roomSheet

            snap: true
            snapSizes: [0.5]
            snapAnimationDuration: 400
        }
    }

    // A sheet that something moves to 0.5 when it tells another size, with reset(), with
    // jumpTo() or, at the first size it tells, with animateTo(). It keeps what it is told
    // and what pixels and availableHeight are while it is told.
    component ListeningSheet: Sheet {
        id: listeningSheet

        property bool listening: false
        property string moves: "jumpTo"
        property list<real> told
        property list<real> pixelsThen
        property list<real> heightThen

        onSizeChanged: {
            if (!listeningSheet.listening)
                return;
            listeningSheet.told.push(listeningSheet.size);
            listeningSheet.pixelsThen.push(listeningSheet.pixels);
            listeningSheet.heightThen.push(listeningSheet.availableHeight);
            if (listeningSheet.size === 0.5)
                return;
            if (listeningSheet.moves === "reset")
                listeningSheet.reset();
            else if (listeningSheet.moves === "jumpTo")
                listeningSheet.jumpTo(0.5);
            else if (listeningSheet.told.length === 1)
                listeningSheet.animateTo(0.5, 100, Easings.linear);
        }
    }

    // A sheet that counts how often it tells its size, from its making on
    component CountingSheet: DraggableScrollableSheet {
        id: countingSheet

        property int told: 0

        anchors.fill: parent
        onSizeChanged: ++countingSheet.told
    }

    // How far the sheets on the standard curve were ahead of those on a line, as shares of
    // the way (test_animateToFollowsItsCurve)
    property list<real> leads

    function createSheet(component: Component, properties: var): DraggableScrollableSheet {
        const sheet = createTemporaryObject(component, testCase.parent, properties) as DraggableScrollableSheet;
        verify(sheet);
        return sheet;
    }

    // The box of an item in the window
    function box(item: Item): rect {
        return item.mapToItem(null, Qt.rect(0, 0, item.width, item.height));
    }

    function waitForFrames() {
        const from = frames.currentFrame;
        tryVerify(() => frames.currentFrame >= from + 2);
    }

    // Puts a finger down at (200, y) and moves it to each of ys, one move a frame, as Qt
    // Quick hands on one touch move a frame. The finger stays down.
    function slowDrag(touch: var, y: real, ys: var) {
        touch.press(0, testCase, 200, y).commit();
        for (const next of ys) {
            testCase.waitForFrames();
            touch.move(0, testCase, 200, next).commit();
        }
        testCase.waitForFrames();
    }

    // Lifts a finger that has rested at (200, y): after 40 ms without a move a pointer
    // has no velocity (flutter 3.47.9: gestures/velocity_tracker.dart:142)
    function releaseAtRest(touch: var, y: real) {
        wait(100);
        touch.release(0, testCase, 200, y).commit();
    }

    // Drags a finger from (200, y) by dy in moves of 10 px every 5 ms and lifts it in the
    // move
    function fling(y: real, dy: real) {
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 200, y).commit();
        const steps = Math.round(Math.abs(dy) / 10);
        for (let i = 1; i <= steps; ++i) {
            wait(5);
            touch.move(0, testCase, 200, y + Math.sign(dy) * 10 * i).commit();
        }
        touch.release(0, testCase, 200, y + Math.sign(dy) * 10 * steps).commit();
    }

    function sizeIs(sheet: DraggableScrollableSheet, size: real): bool {
        return Math.abs(sheet.size - size) < 1e-9;
    }

    function waitForSize(sheet: DraggableScrollableSheet, size: real) {
        tryVerify(() => testCase.sizeIs(sheet, size), 5000, "the size is not " + size);
    }

    Component {
        id: sheetComponent

        Sheet {}
    }

    Component {
        id: listSheetComponent

        ListSheet {}
    }

    Component {
        id: roomComponent

        Room {}
    }

    Component {
        id: listeningComponent

        ListeningSheet {}
    }

    Component {
        id: countingComponent

        CountingSheet {}
    }

    Component {
        id: countingFromAnotherSizeComponent

        CountingSheet {
            initialChildSize: 0.3
        }
    }

    Component {
        id: plainComponent

        DraggableScrollableSheet {}
    }

    FrameAnimation {
        id: frames

        running: true
    }

    SignalSpy {
        id: sizeSpy

        signalName: "sizeChanged"
    }

    // draggable_scrollable_sheet.dart:306-312
    function test_defaults() {
        const sheet = testCase.createSheet(plainComponent, {});
        compare(sheet.initialChildSize, 0.5);
        compare(sheet.minChildSize, 0.25);
        compare(sheet.maxChildSize, 1.0);
        compare(sheet.expand, true);
        compare(sheet.snap, false);
        compare(sheet.snapSizes.length, 0);
        compare(sheet.snapAnimationDuration, 0);
        compare(sheet.size, 0.5);
    }

    // build() (draggable_scrollable_sheet.dart:710-726): the child is as high as the size
    // times the room and lies at its bottom; with expand the sheet fills its room
    function test_layoutExpanded() {
        // without a size of its own the sheet takes the room, its parent
        const sheet = testCase.createSheet(plainComponent, {});
        compare(sheet.width, 400);
        compare(sheet.height, 800);
        compare(sheet.availableWidth, 400);
        compare(sheet.availableHeight, 400);
        compare(sheet.pixels, 400);

        const filled = testCase.createSheet(sheetComponent, {
            "initialChildSize": 0.3
        }) as Sheet;
        compare(testCase.box(filled.body), Qt.rect(0, 560, 400, 240));
        compare(filled.pixels, 240);
        filled.jumpTo(1.0);
        compare(testCase.box(filled.body), Qt.rect(0, 0, 400, 800));
    }

    // An app that gives the sheet a size gives it its room
    function test_layoutInARoomOfItsOwn() {
        const sheet = testCase.createSheet(plainComponent, {
            "y": 200,
            "width": 300,
            "height": 600
        });
        compare(sheet.availableWidth, 300);
        compare(sheet.availableHeight, 300);
        compare(sheet.pixels, 300);
    }

    // Without expand the sheet is only as high as its child
    // (draggable_scrollable_sheet.dart:716-721): the room is its parent
    function test_layoutNotExpanded() {
        const sheet = testCase.createSheet(plainComponent, {
            "expand": false
        });
        compare(sheet.implicitWidth, 400);
        compare(sheet.implicitHeight, 400);
        compare(sheet.width, 400);
        compare(sheet.height, 400);
        compare(sheet.availableHeight, 400);
        sheet.jumpTo(0.75);
        compare(sheet.implicitHeight, 600);
        compare(sheet.height, 600);
        compare(sheet.availableHeight, 600);
        compare(sheet.pixels, 600);
    }

    // The pixels are counted over the way to the largest size
    // (draggable_scrollable_sheet.dart:607-613, 715): 0.4 / 0.8 * (0.8 * 800)
    function test_pixelsWithASmallerLargestSize() {
        const sheet = testCase.createSheet(plainComponent, {
            "maxChildSize": 0.8,
            "initialChildSize": 0.4
        });
        compare(sheet.pixels, 320);
        compare(sheet.availableHeight, 320);
    }

    // A finger drags after 18 px (kTouchSlop, flutter 3.47.9: gestures/constants.dart:65),
    // and the way up to there is not counted (gestures/monodrag.dart:801-812). The sheet
    // stops at its smallest size and follows again with the first move upward
    // (draggable_scrollable_sheet.dart:592, 905-914).
    function test_touchDrag() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        sizeSpy.target = sheet;
        sizeSpy.clear();
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 200, 600).commit();
        const ys = [590, 582, 570, 540, 700, 790, 780];
        // the move to 570 starts the drag; 430 - 160 = 270; 270 - 90 is below 200
        const pixels = [400, 400, 400, 430, 270, 200, 210];
        for (let i = 0; i < ys.length; ++i) {
            testCase.waitForFrames();
            touch.move(0, testCase, 200, ys[i]).commit();
            testCase.waitForFrames();
            fuzzyCompare(sheet.pixels, pixels[i], 0.001, "at " + ys[i]);
        }
        fuzzyCompare(sheet.size, 210 / 800, 1e-9);
        compare(testCase.box(sheet.body), Qt.rect(0, 590, 400, 210));
        verify(sizeSpy.count >= 4);
        testCase.releaseAtRest(touch, 780);
        // without snap the sheet stays where the drag ends
        wait(100);
        fuzzyCompare(sheet.pixels, 210, 0.001);
        compare(sheet.taps, 0);
    }

    // The sheet stops at its largest size and follows again with the first move downward
    function test_touchDragAtTheLargestSize() {
        const sheet = testCase.createSheet(sheetComponent, {
            "initialChildSize": 0.9
        }) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 400, [370, 250]);
        compare(sheet.size, 1.0);
        touch.move(0, testCase, 200, 280).commit();
        testCase.waitForFrames();
        fuzzyCompare(sheet.pixels, 770, 0.001);
        testCase.releaseAtRest(touch, 280);
    }

    // A mouse does not drag the sheet: it is none of the source's dragDevices (flutter
    // 3.47.9: widgets/scroll_configuration.dart:29-37, 120). Its click reaches the content.
    function test_mouseDoesNotDrag() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        mousePress(testCase, 200, 600);
        for (let i = 1; i <= 10; ++i)
            mouseMove(testCase, 200, 600 - 10 * i, 10);
        compare(sheet.size, 0.5);
        mouseRelease(testCase, 200, 500, Qt.LeftButton, Qt.NoModifier, 10);
        compare(sheet.size, 0.5);
        mouseClick(testCase, 200, 600);
        compare(sheet.taps, 1);
    }

    // A drag above the child, in the room that an expanded sheet leaves free, is none
    function test_dragOutsideTheChild() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 300, [270, 200]);
        compare(sheet.size, 0.5);
        touch.release(0, testCase, 200, 200).commit();
    }

    function test_snapRelease_data(): list<var> {
        return [
            {
                "tag": "at rest, nearer to the size below",
                "ys": [570, 520],
                "fling": 0,
                "size": 0.5
            },
            {
                "tag": "at rest, nearer to the size above",
                "ys": [570, 320],
                "fling": 0,
                "size": 1.0
            },
            {
                "tag": "at rest below, nearer to the size above",
                "ys": [630, 680],
                "fling": 0,
                "size": 0.5
            },
            {
                "tag": "at rest below, nearer to the size below",
                "ys": [630, 780],
                "fling": 0,
                "size": 0.25
            },
            {
                "tag": "fast upward",
                "ys": [],
                "fling": -80,
                "size": 1.0
            },
            {
                "tag": "fast downward",
                "ys": [],
                "fling": 80,
                "size": 0.25
            }
        ];
    }

    // The snap after a drag (_SnappingSimulation, draggable_scrollable_sheet.dart:
    // 1187-1211) between the sizes 0.25, 0.5 and 1: a finger at rest lets the sheet go to
    // the nearer size, a moving one to the next size in its direction
    function test_snapRelease(data: var) {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true,
            "snapSizes": [0.5]
        }) as Sheet;
        if (data.fling !== 0) {
            testCase.fling(600, data.fling);
        } else {
            const touch = touchEvent(testCase);
            testCase.slowDrag(touch, 600, data.ys);
            verify(!testCase.sizeIs(sheet, 0.5));
            testCase.releaseAtRest(touch, data.ys[data.ys.length - 1]);
        }
        testCase.waitForSize(sheet, data.size);
        // exactly the snap size (draggable_scrollable_sheet.dart:992-998)
        compare(sheet.size, data.size);
    }

    // Without snapAnimationDuration the snap runs at 1600 px/s at least
    // (draggable_scrollable_sheet.dart:1144-1148, 1156): 130 px in 81.25 ms, of which the
    // snap counts 82 whole ones. With one it takes
    // that time (:1139-1141): 130 px in 2 s are 65 px/s.
    function test_snapAnimationDuration() {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true,
            "snapAnimationDuration": 2000
        }) as Sheet;
        const touch = touchEvent(testCase);
        // 400 + 30 + 240 = 670 px, nearer to 800
        testCase.slowDrag(touch, 600, [570, 540, 300]);
        fuzzyCompare(sheet.pixels, 670, 0.001);
        testCase.releaseAtRest(touch, 300);
        const released = Date.now();
        wait(300);
        const elapsed = (Date.now() - released) / 1000;
        // 65 px/s; two frames and the timer's grain as the tolerance
        verify(Math.abs(sheet.pixels - (670 + 65 * elapsed)) < 65 * 0.1, "after " + elapsed + " s at " + sheet.pixels);
        testCase.waitForSize(sheet, 1.0);
    }

    // Without snap the sheet stays where the drag ends, however fast (the source's coasting
    // is not ported)
    function test_noSnapWithoutSnap() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        testCase.fling(600, -80);
        const size = sheet.size;
        verify(size > 0.5);
        verify(size < 0.7);
        wait(200);
        compare(sheet.size, size);
    }

    // snap that is turned on snaps a sheet that was dragged, and no other
    // (draggable_scrollable_sheet.dart:757-773, 927)
    function test_snapTurnedOn() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 600, [570, 520]);
        testCase.releaseAtRest(touch, 520);
        fuzzyCompare(sheet.pixels, 450, 0.001);
        // 450 px between 200 and 800
        sheet.snap = true;
        testCase.waitForSize(sheet, 0.25);

        const moved = testCase.createSheet(sheetComponent, {}) as Sheet;
        moved.jumpTo(0.6);
        moved.snap = true;
        wait(200);
        compare(moved.size, 0.6);
    }

    // DraggableScrollableController.animateTo (draggable_scrollable_sheet.dart:133-165):
    // from the size to the given one, within the sheet's ends, in the time, and no snap
    // after it
    function test_animateTo() {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true
        }) as Sheet;
        sheet.animateTo(0.75, 400, Easings.linear);
        compare(sheet.size, 0.5);
        wait(100);
        verify(sheet.size > 0.5);
        verify(sheet.size < 0.75);
        testCase.waitForSize(sheet, 0.75);
        wait(200);
        compare(sheet.size, 0.75);

        sheet.maxChildSize = 0.9;
        sheet.animateTo(1.0, 50, Easings.standard);
        testCase.waitForSize(sheet, 0.9);
        sheet.animateTo(0.0, 50, Easings.standard);
        testCase.waitForSize(sheet, 0.25);
    }

    // The lead of a sheet on a curve over one on a line, while the one on the line is
    // between 0.2 and 0.7 of the way from 0.5 to 1
    function noteLead(curved: DraggableScrollableSheet, line: DraggableScrollableSheet) {
        const way = (line.size - 0.5) / 0.5;
        if (way >= 0.2 && way <= 0.7)
            testCase.leads.push((curved.size - line.size) / 0.5);
    }

    // animateTo follows the curve it is given (draggable_scrollable_sheet.dart:160-164, the
    // curve at :163). On the standard curve, Cubic(0.2, 0.0, 0.0, 1.0), a sheet is at 0.88
    // of its way at half the time, where one on a line is at the middle, and it is ahead
    // of the one on a line by 0.30 of the way after 0.2 of the time, by 0.38 at half of it
    // and by 0.26 after 0.7 of it, and by no less between them. The test reads no clock:
    // the two sheets begin in the same turn, so the animations' one clock moves both, and
    // they are compared whenever the curved one tells its size. Should that one be told
    // before the other has moved in a step, its lead only looks larger.
    function test_animateToFollowsItsCurve() {
        const curved = testCase.createSheet(sheetComponent, {}) as Sheet;
        const line = testCase.createSheet(sheetComponent, {}) as Sheet;
        testCase.leads = [];
        curved.sizeChanged.connect(() => testCase.noteLead(curved, line));
        curved.animateTo(1.0, 1000, Easings.standard);
        line.animateTo(1.0, 1000, Easings.linear);
        testCase.waitForSize(curved, 1.0);
        testCase.waitForSize(line, 1.0);
        verify(testCase.leads.length > 0, "no step between 0.2 and 0.7 of the time");
        for (const lead of testCase.leads)
            verify(lead > 0.15, "the sheet on the curve is ahead by " + lead + " of the way");
    }

    // DraggableScrollableController.jumpTo (draggable_scrollable_sheet.dart:179-191)
    function test_jumpTo() {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true
        }) as Sheet;
        sheet.jumpTo(0.7);
        compare(sheet.size, 0.7);
        wait(200);
        compare(sheet.size, 0.7);
        sheet.jumpTo(1.5);
        compare(sheet.size, 1.0);
        sheet.jumpTo(0.0);
        compare(sheet.size, 0.25);
        // it ends an animation
        sheet.animateTo(1.0, 400, Easings.linear);
        wait(50);
        sheet.jumpTo(0.4);
        wait(200);
        compare(sheet.size, 0.4);
    }

    // DraggableScrollableController.reset (draggable_scrollable_sheet.dart:194-197, 833-844):
    // the initial size, an animation ended, and the sheet counts as neither changed nor
    // dragged
    function test_reset() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        sheet.jumpTo(0.8);
        sheet.reset();
        compare(sheet.size, 0.5);
        sheet.initialChildSize = 0.3;
        compare(sheet.size, 0.3);

        sheet.animateTo(1.0, 400, Easings.linear);
        wait(50);
        sheet.reset();
        compare(sheet.size, 0.3);
        wait(200);
        compare(sheet.size, 0.3);

        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 700, [670, 620]);
        testCase.releaseAtRest(touch, 620);
        fuzzyCompare(sheet.pixels, 290, 0.001);
        sheet.reset();
        compare(sheet.size, 0.3);
        sheet.snap = true;
        sheet.initialChildSize = 0.4;
        wait(200);
        compare(sheet.size, 0.4);
    }

    // What hears sizeChanged() may move the sheet in it, with reset(), jumpTo() or
    // animateTo(), as the Scaffold resets its bottom sheet from the sheet's notification
    // (scaffold.dart:2529-2546; draggable_scrollable_sheet.dart:591-605, 833-844): the sheet
    // then has the size it was last given, and an animation begun there runs to its end.
    // What hears it finds the new size, while pixels and availableHeight are still those of
    // the size before.
    function test_movedWhileItTellsItsSize_data(): list<var> {
        return [
            {
                "tag": "reset",
                "moves": "reset"
            },
            {
                "tag": "jumpTo",
                "moves": "jumpTo"
            },
            {
                "tag": "animateTo",
                "moves": "animateTo"
            }
        ];
    }

    function test_movedWhileItTellsItsSize(data: var) {
        const sheet = testCase.createSheet(listeningComponent, {
            "moves": data.moves
        }) as ListeningSheet;
        failOnWarning(/.?/);
        sheet.jumpTo(0.8);
        compare(sheet.size, 0.8);
        fuzzyCompare(sheet.pixels, 640, 0.001);
        sheet.listening = true;
        sheet.jumpTo(0.6);
        if (data.moves === "animateTo") {
            // the animation has begun and not yet moved
            compare(sheet.size, 0.6);
            testCase.waitForSize(sheet, 0.5);
            wait(200);
            compare(sheet.size, 0.5);
            verify(sheet.told.length >= 2);
            compare(sheet.told[sheet.told.length - 1], 0.5);
            for (let i = 1; i < sheet.told.length; ++i)
                verify(sheet.told[i] < sheet.told[i - 1], "told " + sheet.told);
        } else {
            compare(sheet.size, 0.5);
            compare(sheet.told, [0.6, 0.5]);
        }
        compare(sheet.told[0], 0.6);
        fuzzyCompare(sheet.pixels, 400, 0.001);
        compare(sheet.availableHeight, 400);
        // inside the handler: the 640 px of the size 0.8
        fuzzyCompare(sheet.pixelsThen[0], 640, 0.001);
        fuzzyCompare(sheet.heightThen[0], 640, 0.001);
    }

    // A sheet at the default initial size tells no size when it is made, since it is there
    // from the beginning; one with another initial size tells that one, once
    function test_sizeToldWhenMade_data(): list<var> {
        return [
            {
                "tag": "default",
                "component": countingComponent,
                "size": 0.5,
                "told": 0
            },
            {
                "tag": "another",
                "component": countingFromAnotherSizeComponent,
                "size": 0.3,
                "told": 1
            }
        ];
    }

    function test_sizeToldWhenMade(data: var) {
        const sheet = testCase.createSheet(data.component, {}) as CountingSheet;
        compare(sheet.size, data.size);
        compare(sheet.told, data.told);
        sheet.jumpTo(0.7);
        compare(sheet.told, data.told + 1);
    }

    // A drag that moves the sheet ends a running animation
    // (draggable_scrollable_sheet.dart:572-575, 147-152)
    function test_dragCancelsAnimation() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        sheet.animateTo(1.0, 3000, Easings.linear);
        wait(50);
        const touch = touchEvent(testCase);
        // a press alone does not end it
        touch.press(0, testCase, 200, 700).commit();
        const pressed = sheet.size;
        wait(100);
        verify(sheet.size > pressed);
        for (const y of [730, 760]) {
            testCase.waitForFrames();
            touch.move(0, testCase, 200, y).commit();
        }
        testCase.waitForFrames();
        const dragged = sheet.size;
        wait(200);
        compare(sheet.size, dragged);
        testCase.releaseAtRest(touch, 760);
        compare(sheet.size, dragged);
        verify(dragged < 0.7);
    }

    // A press holds a sheet that snaps, and lifting the finger without a drag lets it snap
    // again from where it is (flutter 3.47.9: widgets/scrollable.dart:863-866, 895-909,
    // widgets/scroll_activity.dart:238-241; draggable_scrollable_sheet.dart:896-902)
    function test_pressHoldsASnap() {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true,
            "snapAnimationDuration": 3000
        }) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 600, [570, 540, 300]);
        testCase.releaseAtRest(touch, 300);
        wait(100);
        verify(sheet.pixels > 670);
        touch.press(0, testCase, 200, 700).commit();
        const held = sheet.size;
        verify(held < 1.0);
        wait(200);
        compare(sheet.size, held);
        touch.release(0, testCase, 200, 700).commit();
        wait(100);
        verify(sheet.size > held);
        testCase.waitForSize(sheet, 1.0);
    }

    // animateTo ends a drag (position.goIdle(), draggable_scrollable_sheet.dart:142; flutter
    // 3.47.9: widgets/scroll_position_with_single_context.dart:113-126,
    // widgets/scrollable.dart:882-893, 915-917): the finger moves nothing more, the animation
    // runs through, and the lift does not snap. The finger drags again once it has come down
    // anew.
    function test_animateToEndsADrag() {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true
        }) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 600, [570, 540]);
        fuzzyCompare(sheet.pixels, 430, 0.001);
        sheet.animateTo(0.75, 300, Easings.linear);
        for (const y of [620, 700]) {
            touch.move(0, testCase, 200, y).commit();
            testCase.waitForFrames();
        }
        verify(sheet.pixels > 430);
        testCase.waitForSize(sheet, 0.75);
        testCase.releaseAtRest(touch, 700);
        wait(200);
        compare(sheet.size, 0.75);
        testCase.slowDrag(touch, 400, [430, 460]);
        fuzzyCompare(sheet.pixels, 570, 0.001);
        testCase.releaseAtRest(touch, 460);
        testCase.waitForSize(sheet, 1.0);
    }

    // jumpTo does the same (draggable_scrollable_sheet.dart:184)
    function test_jumpToEndsADrag() {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true
        }) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 600, [570, 540]);
        sheet.jumpTo(0.7);
        touch.move(0, testCase, 200, 640).commit();
        testCase.waitForFrames();
        compare(sheet.size, 0.7);
        testCase.releaseAtRest(touch, 640);
        wait(200);
        compare(sheet.size, 0.7);
    }

    // snap that is turned on under a finger snaps the sheet and ends the drag: the source's
    // goBallistic gives the drag up (draggable_scrollable_sheet.dart:757-773, 946-948)
    function test_snapTurnedOnEndsADrag() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 600, [570, 520]);
        fuzzyCompare(sheet.pixels, 450, 0.001);
        // 450 px between 200 and 800
        sheet.snap = true;
        testCase.waitForFrames();
        touch.move(0, testCase, 200, 400).commit();
        testCase.waitForSize(sheet, 0.25);
        touch.move(0, testCase, 200, 300).commit();
        testCase.waitForFrames();
        compare(sheet.size, 0.25);
        testCase.releaseAtRest(touch, 300);
        compare(sheet.size, 0.25);
    }

    // A room that changes while the sheet snaps: the snap runs in the pixels it began with
    // and ends beside its snap size, and the sheet then snaps again from where it is. In the
    // source the list's new dimensions ask the position, idle by then, to settle (flutter
    // 3.47.9: widgets/scroll_activity.dart:181-188, widgets/scroll_position.dart:733-737;
    // draggable_scrollable_sheet.dart:927, 940-946).
    function test_roomChangesWhileTheSheetSnaps() {
        const room = createTemporaryObject(roomComponent, testCase.parent, {
            "height": 400
        }) as Room;
        verify(room);
        const touch = touchEvent(testCase);
        // 200 + 30 + 90 = 320 px of 400, nearer to the largest size
        testCase.slowDrag(touch, 300, [270, 240, 150]);
        fuzzyCompare(room.sheet.pixels, 320, 0.001);
        testCase.releaseAtRest(touch, 150);
        wait(100);
        verify(room.sheet.size > 0.8);
        verify(room.sheet.size < 1.0);
        room.height = 800;
        testCase.waitForSize(room.sheet, 1.0);
        compare(room.sheet.size, 1.0);
    }

    // A room without a height for a moment: the snap gets nowhere in it, and the sheet
    // snaps once it has a room again
    function test_roomOfNoHeightWhileTheSheetSnaps() {
        const room = createTemporaryObject(roomComponent, testCase.parent, {}) as Room;
        verify(room);
        const touch = touchEvent(testCase);
        // 400 + 30 + 190 = 620 px of 800, nearer to the largest size
        testCase.slowDrag(touch, 600, [570, 540, 350]);
        testCase.releaseAtRest(touch, 350);
        wait(100);
        verify(room.sheet.size < 1.0);
        room.height = 0;
        wait(500);
        verify(room.sheet.size < 1.0);
        room.height = 800;
        testCase.waitForSize(room.sheet, 1.0);
    }

    // A sheet at rest that was dragged and is on no snap size any more, because its ends or
    // its room changed, snaps; one that a function moved does not
    // (draggable_scrollable_sheet.dart:927)
    function test_endsChangeUnderADraggedSheet() {
        const sheet = testCase.createSheet(sheetComponent, {
            "snap": true
        }) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 600, [630, 780]);
        testCase.releaseAtRest(touch, 780);
        testCase.waitForSize(sheet, 0.25);
        sheet.minChildSize = 0.2;
        testCase.waitForSize(sheet, 0.2);
        compare(sheet.size, 0.2);

        const moved = testCase.createSheet(sheetComponent, {
            "snap": true
        }) as Sheet;
        moved.jumpTo(0.25);
        moved.minChildSize = 0.2;
        wait(200);
        compare(moved.size, 0.25);
    }

    // A new initialChildSize moves the sheet only as long as it has not changed, by a drag
    // or by a function (draggable_scrollable_sheet.dart:534-546, 636-640)
    function test_initialChildSize() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        sheet.initialChildSize = 0.3;
        compare(sheet.size, 0.3);
        sheet.initialChildSize = 0.6;
        compare(sheet.size, 0.6);
        sheet.jumpTo(0.7);
        sheet.initialChildSize = 0.4;
        compare(sheet.size, 0.7);

        const dragged = testCase.createSheet(sheetComponent, {}) as Sheet;
        const touch = touchEvent(testCase);
        testCase.slowDrag(touch, 600, [570, 520]);
        testCase.releaseAtRest(touch, 520);
        fuzzyCompare(dragged.pixels, 450, 0.001);
        dragged.initialChildSize = 0.3;
        fuzzyCompare(dragged.pixels, 450, 0.001);

        const animated = testCase.createSheet(sheetComponent, {}) as Sheet;
        animated.animateTo(0.6, 20, Easings.linear);
        testCase.waitForSize(animated, 0.6);
        animated.initialChildSize = 0.3;
        compare(animated.size, 0.6);
    }

    // New ends keep a changed sheet within them and leave an unchanged one at its initial
    // size (draggable_scrollable_sheet.dart:636-640)
    function test_endsChange() {
        const sheet = testCase.createSheet(sheetComponent, {}) as Sheet;
        sheet.jumpTo(0.9);
        sheet.maxChildSize = 0.6;
        compare(sheet.size, 0.6);
        sheet.minChildSize = 0.6;
        sheet.maxChildSize = 1.0;
        compare(sheet.size, 0.6);
        sheet.minChildSize = 0.7;
        compare(sheet.size, 0.7);

        const unchanged = testCase.createSheet(sheetComponent, {});
        unchanged.maxChildSize = 0.8;
        compare(unchanged.size, 0.5);
    }

    // A drag that begins on a Flickable that can scroll vertically is the Flickable's; one
    // on a list with nothing to scroll moves the sheet
    function test_scrollingFlickable() {
        const sheet = testCase.createSheet(listSheetComponent, {}) as ListSheet;
        verify(sheet.list.contentHeight > sheet.list.height);
        testCase.fling(700, -100);
        compare(sheet.size, 0.5);
        tryVerify(() => sheet.list.contentY > 0);
        tryCompare(sheet.list, "moving", false);
        // also at its end, where it scrolls back only
        sheet.list.positionViewAtEnd();
        testCase.fling(700, -100);
        compare(sheet.size, 0.5);
        tryCompare(sheet.list, "moving", false);

        sheet.list.model = 3;
        tryVerify(() => sheet.list.contentHeight < sheet.list.height);
        testCase.fling(700, -100);
        verify(sheet.size > 0.5);
    }
}
