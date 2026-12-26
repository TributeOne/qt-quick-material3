// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import QtQuick.Templates as T
import Material3

// The BottomSheet as the source's modal bottom sheet (showModalBottomSheet,
// bottom_sheet.dart:1386-1448) when it has opened: its place and size, the height rules,
// the drag handle, the colors, the barrier, the drag and its end, what a list inside does
// with a drag, the pointer while it closes, assistive technology; and barrierColor of
// Dialog and AlertDialog. The moments of the opening, the closing and the motion after a
// drag are in tst_bottomsheetanimation.cpp, on a clock of the test's own.
//
// The window is 700 x 800, wider than the sheet's largest width: a sheet without isScrollControlled is at most 9/16 of it, 450
// high (bottom_sheet.dart:34, 643-651).
//
// Drags are given by the mouse with the delay between the moves of the test functions, from
// which Qt computes the velocity: 10 px every 10 ms is fast (Qt gives about 900 px/s, more
// than 700), 4 px every 100 ms slow (about 40 px/s).
TestCase {
    id: testCase

    name: "BottomSheet"
    when: windowShown
    width: 700
    height: 800

    // A sheet as an app writes it: content of a given implicit height, as wide as the sheet
    component Sheet: BottomSheet {
        id: sheet

        property real bodyHeight: 200
        property int presses: 0
        property bool tappable: true

        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Light

        Rectangle {
            width: sheet.availableWidth
            implicitHeight: sheet.bodyHeight
            color: "transparent"

            TapHandler {
                enabled: sheet.tappable
                onTapped: ++sheet.presses
            }
        }
    }

    // A sheet with a list that scrolls inside, and a part above it that does not
    component ListSheet: BottomSheet {
        id: listSheet

        property alias list: list

        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Light
        isScrollControlled: true

        Column {
            width: listSheet.availableWidth

            Item {
                width: parent.width
                height: 60
            }

            ListView {
                id: list

                width: parent.width
                height: 300
                model: 40
                delegate: Item {
                    required property int index

                    width: ListView.view.width
                    height: 48
                }
            }
        }
    }

    // What lies below the sheet: counts presses
    component Below: MouseArea {
        property int presses: 0

        anchors.fill: parent
        onPressed: ++presses
    }

    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createSheet(component: Component, properties: var): BottomSheet {
        const sheet = createTemporaryObject(component, testCase, properties) as BottomSheet;
        verify(sheet);
        return sheet;
    }

    function openSheet(component: Component, properties: var): BottomSheet {
        const sheet = testCase.createSheet(component, properties);
        sheet.open();
        tryCompare(sheet, "opened", true);
        return sheet;
    }

    // The box of an item in the window
    function box(item: Item): rect {
        return item.mapToItem(null, Qt.rect(0, 0, item.width, item.height));
    }

    function compareBox(actual: rect, expected: var, tolerance: real, what: string) {
        fuzzyCompare(actual.x, expected[0], tolerance, what + " x");
        fuzzyCompare(actual.y, expected[1], tolerance, what + " y");
        fuzzyCompare(actual.width, expected[2], tolerance, what + " width");
        fuzzyCompare(actual.height, expected[3], tolerance, what + " height");
    }

    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(sameColor(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    // The top of the sheet in the window
    function topOf(sheet: BottomSheet): real {
        return testCase.box(sheet.background).y;
    }

    // Whether the sheet is back where it is when open
    function isOpenAt(sheet: BottomSheet, top: real): bool {
        return Math.abs(testCase.topOf(sheet) - top) < 0.01;
    }

    // Drags with the mouse from (x, y) of the window by dy, in steps of step pixels every
    // delay milliseconds; the release follows after the same delay
    function drag(x: real, y: real, dy: real, step: real, delay: int) {
        mousePress(testCase, x, y);
        testCase.skipIfActivationLost();
        const steps = Math.round(Math.abs(dy) / step);
        for (let i = 1; i <= steps; ++i)
            mouseMove(testCase, x, y + Math.sign(dy) * step * i, delay);
        mouseRelease(testCase, x, y + Math.sign(dy) * step * steps, Qt.LeftButton, Qt.NoModifier, delay);
    }

    function waitForFrames() {
        const from = frames.currentFrame;
        tryVerify(() => frames.currentFrame >= from + 2);
    }

    // The scrim of an open popup: the item Qt Quick Controls puts below it in the overlay
    function barrierOf(popup: T.Popup): Rectangle {
        const overlay = popup.background.parent.parent;
        for (let i = 0; i < overlay.children.length; ++i) {
            const child = overlay.children[i] as DialogBarrier;
            if (child && child.dialog === popup)
                return child;
        }
        return null;
    }

    // maxWidth 640 (bottom_sheet_defaults_m3.g.dart:18), in the middle (Alignment.bottomCenter,
    // bottom_sheet.dart:442-448); the sheet's bottom is the window's (bottom_sheet.dart:653-655)
    function test_placeAndSize() {
        const sheet = testCase.openSheet(sheetComponent, {});
        testCase.compareBox(testCase.box(sheet.background), [30, 600, 640, 200], 0, "sheet");
        compare(sheet.dragHandleItem, null);
    }

    // A sheet in an item that is not at the window's origin still lies at the window's
    // bottom, in its middle
    function test_parentAnywhere() {
        const host = createTemporaryObject(offsetHost, testCase) as Item;
        const sheet = createTemporaryObject(sheetComponent, host) as BottomSheet;
        sheet.parent = host;
        sheet.open();
        tryCompare(sheet, "opened", true);
        testCase.compareBox(testCase.box(sheet.background), [30, 600, 640, 200], 0, "sheet");
    }

    // The heights (bottom_sheet.dart:643-651): shrink-wrapped, at most 9/16 of the room
    // without isScrollControlled, the whole room with it
    function test_height_data(): list<var> {
        return [
            {
                "tag": "shrink-wrapped",
                "properties": {
                    "bodyHeight": 120
                },
                "height": 120
            },
            {
                "tag": "at most 9/16",
                "properties": {
                    "bodyHeight": 700
                },
                "height": 450
            },
            {
                "tag": "other ratio",
                "properties": {
                    "bodyHeight": 700,
                    "scrollControlDisabledMaxHeightRatio": 0.25
                },
                "height": 200
            },
            {
                "tag": "scroll controlled",
                "properties": {
                    "bodyHeight": 700,
                    "isScrollControlled": true
                },
                "height": 700
            },
            {
                "tag": "scroll controlled, the whole window",
                "properties": {
                    "bodyHeight": 1000,
                    "isScrollControlled": true
                },
                "height": 800
            },
            {
                "tag": "with the handle",
                "properties": {
                    "bodyHeight": 120,
                    "showDragHandle": true
                },
                "height": 168
            }
        ];
    }

    function test_height(data: var) {
        const sheet = testCase.openSheet(sheetComponent, data.properties);
        compare(sheet.height, data.height);
        compare(testCase.topOf(sheet), 800 - data.height);
    }

    // useSafeArea keeps the top, left and right insets of the window and not the bottom
    // one (bottom_sheet.dart:1244-1246). Without it the sheet may reach the window's top.
    function test_safeArea_data(): list<var> {
        return [
            {
                "tag": "kept",
                "useSafeArea": true,
                "box": [50, 600, 610, 200],
                "fullHeight": 760
            },
            {
                "tag": "not kept",
                "useSafeArea": false,
                "box": [30, 600, 640, 200],
                "fullHeight": 800
            }
        ];
    }

    function test_safeArea(data: var) {
        const sheet = testCase.createSheet(sheetComponent, {
            "useSafeArea": data.useSafeArea
        });
        const overlay = sheet.Overlay.overlay;
        overlay.SafeArea.additionalMargins.top = 40;
        overlay.SafeArea.additionalMargins.left = 50;
        overlay.SafeArea.additionalMargins.right = 40;
        overlay.SafeArea.additionalMargins.bottom = 20;
        try {
            sheet.open();
            tryCompare(sheet, "opened", true);
            testCase.compareBox(testCase.box(sheet.background), data.box, 0.001, "sheet");
            sheet.isScrollControlled = true;
            (sheet as Sheet).bodyHeight = 2000;
            compare(sheet.height, data.fullHeight);
        } finally {
            overlay.SafeArea.additionalMargins.top = 0;
            overlay.SafeArea.additionalMargins.left = 0;
            overlay.SafeArea.additionalMargins.right = 0;
            overlay.SafeArea.additionalMargins.bottom = 0;
        }
    }

    // The surface: surfaceContainerLow (bottom_sheet_defaults_m3.g.dart:25), the upper
    // corners 28 and the lower ones square (bottom_sheet_defaults_m3.g.dart:15-17), no
    // shadow (a transparent shadow color, bottom_sheet_defaults_m3.g.dart:31)
    function test_surface_data(): list<var> {
        return [
            {
                "tag": "light",
                "dark": false
            },
            {
                "tag": "dark",
                "dark": true
            }
        ];
    }

    function test_surface(data: var) {
        const sheet = testCase.createSheet(sheetComponent, {});
        sheet.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        sheet.open();
        tryCompare(sheet, "opened", true);
        const surface = sheet.background as Rectangle;
        testCase.compareColor(surface.color, sheet.Theme.colorScheme.surfaceContainerLow, "color");
        compare(surface.topLeftRadius, 28);
        compare(surface.topRightRadius, 28);
        compare(surface.bottomLeftRadius, 0);
        compare(surface.bottomRightRadius, 0);
        compare(surface.children.length > 0 ? surface.children[0] instanceof ElevationShadow : false, false);
    }

    function test_backgroundColor() {
        const sheet = testCase.openSheet(sheetComponent, {
            "backgroundColor": "#123456"
        });
        testCase.compareColor((sheet.background as Rectangle).color, "#123456", "color");
    }

    // The drag handle: 32 x 4, radius 2, onSurfaceVariant at full opacity, in the middle of
    // a 48 x 48 box at the top (bottom_sheet.dart:495-512, bottom_sheet_defaults_m3.g.dart:
    // 37-40); the content begins 48 below the top (bottom_sheet.dart:429-438)
    function test_dragHandle() {
        const sheet = testCase.openSheet(sheetComponent, {
            "showDragHandle": true,
            "bodyHeight": 100
        });
        const bar = sheet.dragHandleItem as Rectangle;
        verify(bar);
        testCase.compareBox(testCase.box(bar), [334, 652 + 22, 32, 4], 0, "handle");
        compare(bar.radius, 2);
        testCase.compareColor(bar.color, sheet.Theme.colorScheme.onSurfaceVariant, "handle color");
        compare(sheet.topPadding, 48);
        compare(testCase.box(sheet.contentItem).y, 700);
        sheet.Theme.brightness = Theme.Dark;
        testCase.compareColor(bar.color, sheet.Theme.colorScheme.onSurfaceVariant, "dark handle color");
    }

    function test_noHandleNoPadding() {
        const sheet = testCase.openSheet(sheetComponent, {});
        compare(sheet.topPadding, 0);
        compare(testCase.box(sheet.contentItem).y, 600);
    }

    // The scrim: the color scheme's scrim at 32 % by default (bottom_sheet_defaults_m3.g.dart:
    // 34, bottom_sheet.dart:1432-1437), or barrierColor, at full strength when open
    function test_barrierColor_data(): list<var> {
        return [
            {
                "tag": "default",
                "properties": {},
                "color": ""
            },
            {
                "tag": "black 54 %",
                "properties": {
                    "barrierColor": Qt.rgba(0, 0, 0, 0.54)
                },
                "color": "#8a000000"
            }
        ];
    }

    function test_barrierColor(data: var) {
        const sheet = testCase.openSheet(sheetComponent, data.properties);
        const barrier = testCase.barrierOf(sheet);
        verify(barrier);
        const scrim = sheet.Theme.colorScheme.scrim;
        const expected = data.color === "" ? Qt.rgba(scrim.r, scrim.g, scrim.b, 0.32) : data.color;
        testCase.compareColor(sheet.barrierColor, expected, "barrierColor");
        testCase.compareColor(barrier.color, expected, "barrier");
        compare(barrier.opacity, 1);
    }

    // The same property on Dialog and AlertDialog (showDialog's barrierColor,
    // dialog.dart:1656-1662, dialog_defaults_m3.g.dart:36)
    function test_dialogBarrierColor_data(): list<var> {
        return [
            {
                "tag": "Dialog, default",
                "component": dialogComponent,
                "color": ""
            },
            {
                "tag": "Dialog, black 54 %",
                "component": dialogComponent,
                "color": "#8a000000"
            },
            {
                "tag": "AlertDialog, default",
                "component": alertComponent,
                "color": ""
            },
            {
                "tag": "AlertDialog, black 54 %",
                "component": alertComponent,
                "color": "#8a000000"
            }
        ];
    }

    function test_dialogBarrierColor(data: var) {
        const dialog = createTemporaryObject(data.component, testCase) as Dialog;
        verify(dialog);
        if (data.color !== "")
            dialog.barrierColor = data.color;
        dialog.open();
        tryCompare(dialog, "opened", true);
        const scrim = dialog.Theme.colorScheme.scrim;
        const expected = data.color === "" ? Qt.rgba(scrim.r, scrim.g, scrim.b, 0.32) : data.color;
        const barrier = testCase.barrierOf(dialog);
        verify(barrier);
        testCase.compareColor(barrier.color, expected, "barrier");
        tryCompare(barrier, "opacity", 1);
    }

    // A tap on the scrim closes the sheet when it is released, and Escape does, with
    // isDismissible (bottom_sheet.dart:951, 1178; flutter 3.47.9: widgets/routes.dart:
    // 980-984); without it neither does, and nothing below gets the press
    function test_dismissible_data(): list<var> {
        return [
            {
                "tag": "dismissible",
                "dismissible": true
            },
            {
                "tag": "not dismissible",
                "dismissible": false
            }
        ];
    }

    function test_dismissible(data: var) {
        const below = createTemporaryObject(belowComponent, testCase.parent) as Below;
        const sheet = testCase.openSheet(sheetComponent, {
            "isDismissible": data.dismissible
        });
        mousePress(testCase, 350, 100);
        testCase.skipIfActivationLost();
        verify(sheet.opened);
        mouseRelease(testCase, 350, 100);
        compare(below.presses, 0);
        if (data.dismissible) {
            tryCompare(sheet, "visible", false);
            return;
        }
        wait(300);
        verify(sheet.opened);
        keyClick(Qt.Key_Escape);
        wait(300);
        verify(sheet.opened);
    }

    function test_escape() {
        const sheet = testCase.openSheet(sheetComponent, {});
        keyClick(Qt.Key_Escape);
        tryCompare(sheet, "visible", false);
    }

    // During a drag the sheet follows the pointer: the value goes down by dy / height
    // (bottom_sheet.dart:314), and the sheet's top moves by dy
    function test_dragFollows() {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 400
        });
        compare(testCase.topOf(sheet), 400);
        mousePress(testCase, 350, 500);
        testCase.skipIfActivationLost();
        mouseMove(testCase, 350, 510, 50);
        // the move that starts the drag is not counted (DragStartBehavior.start, flutter
        // 3.47.9: gestures/monodrag.dart:801-812)
        compare(testCase.topOf(sheet), 400);
        mouseMove(testCase, 350, 540, 50);
        fuzzyCompare(testCase.topOf(sheet), 430, 0.001);
        mouseMove(testCase, 350, 620, 50);
        fuzzyCompare(testCase.topOf(sheet), 510, 0.001);
        // upward no further than open
        mouseMove(testCase, 350, 300, 50);
        fuzzyCompare(testCase.topOf(sheet), 400, 0.001);
        mouseRelease(testCase, 350, 300, Qt.LeftButton, Qt.NoModifier, 200);
        verify(sheet.opened);
    }

    // A finger drags only after 18 px (kTouchSlop, flutter 3.47.9: gestures/constants.dart:
    // 65, gestures/events.dart:2552-2563), and the way up to there is not counted. Qt Quick
    // compresses touch moves to one per frame: the test waits for two frames between them.
    function test_touchDrag() {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 400
        });
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 350, 500).commit();
        const ys = [510, 518, 530, 560];
        // the move to 530 starts the drag and is not counted
        const tops = [400, 400, 400, 430];
        for (let i = 0; i < ys.length; ++i) {
            testCase.waitForFrames();
            touch.move(0, testCase, 350, ys[i]).commit();
            testCase.waitForFrames();
            fuzzyCompare(testCase.topOf(sheet), tops[i], 0.001, "at " + ys[i]);
        }
        wait(200);
        touch.move(0, testCase, 350, 560).commit();
        wait(50);
        touch.release(0, testCase, 350, 560).commit();
        tryVerify(() => testCase.isOpenAt(sheet, 400));
        verify(sheet.opened);
    }

    // The end of a drag (bottom_sheet.dart:330-345): a slow one closes below half the
    // sheet's height and goes back above it; a fast downward one closes also above half;
    // a fast upward one does not close
    function test_release_data(): list<var> {
        return [
            {
                "tag": "slow, above half",
                "dy": 160,
                "step": 4,
                "delay": 100,
                "closes": false
            },
            {
                "tag": "slow, below half",
                "dy": 240,
                "step": 4,
                "delay": 100,
                "closes": true
            },
            {
                "tag": "fast downward, above half",
                "dy": 80,
                "step": 10,
                "delay": 10,
                "closes": true
            },
            {
                "tag": "fast upward",
                "dy": -80,
                "step": 10,
                "delay": 10,
                "closes": false
            }
        ];
    }

    function test_release(data: var) {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 400
        });
        if (data.dy < 0) {
            // drag it down slowly first, so that the fast upward drag has room
            testCase.drag(350, 500, 40, 4, 100);
            tryVerify(() => testCase.isOpenAt(sheet, 400));
        }
        testCase.drag(350, 500, data.dy, data.step, data.delay);
        if (data.closes) {
            tryCompare(sheet, "visible", false);
        } else {
            tryVerify(() => testCase.isOpenAt(sheet, 400));
            verify(sheet.visible);
            wait(300);
            verify(sheet.opened);
        }
    }

    // With the drag handle, a drag on it moves the sheet as a drag on the rest does
    function test_dragOnTheHandle() {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 352,
            "showDragHandle": true
        });
        testCase.drag(350, 424, 240, 4, 100);
        tryCompare(sheet, "visible", false);
    }

    // enableDrag false (bottom_sheet.dart:407-414, 450-457): only the handle drags, and
    // without a handle nothing does
    function test_enableDrag_data(): list<var> {
        return [
            {
                "tag": "handle, drag on the handle",
                "showDragHandle": true,
                "y": 424,
                "moves": true
            },
            {
                "tag": "handle, drag on the content",
                "showDragHandle": true,
                "y": 600,
                "moves": false
            },
            {
                "tag": "no handle",
                "showDragHandle": false,
                "y": 500,
                "moves": false
            }
        ];
    }

    function test_enableDrag(data: var) {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": data.showDragHandle ? 352 : 400,
            "showDragHandle": data.showDragHandle,
            "enableDrag": false
        });
        mousePress(testCase, 350, data.y);
        testCase.skipIfActivationLost();
        for (let i = 1; i <= 10; ++i)
            mouseMove(testCase, 350, data.y + 5 * i, 20);
        if (data.moves)
            verify(testCase.topOf(sheet) > 420);
        else
            compare(testCase.topOf(sheet), 400);
        mouseRelease(testCase, 350, data.y + 50, Qt.LeftButton, Qt.NoModifier, 200);
    }

    // A list that scrolls keeps its drag: it scrolls and the sheet stays; a drag on the
    // part above it moves the sheet (in the source the list wins the gesture arena while
    // it can scroll, flutter 3.47.9: widgets/scrollable.dart, physics.shouldAcceptUserOffset)
    function test_innerList() {
        const sheet = testCase.openSheet(listSheetComponent, {}) as ListSheet;
        compare(testCase.topOf(sheet), 440);
        // up on the list: the list scrolls
        mousePress(testCase, 350, 700);
        testCase.skipIfActivationLost();
        for (let i = 1; i <= 10; ++i)
            mouseMove(testCase, 350, 700 - 10 * i, 20);
        mouseRelease(testCase, 350, 600, Qt.LeftButton, Qt.NoModifier, 20);
        verify(sheet.list.contentY > 50);
        compare(testCase.topOf(sheet), 440);
        tryCompare(sheet.list, "moving", false);
        // down on the list scrolls it back, the sheet stays
        mousePress(testCase, 350, 600);
        for (let i = 1; i <= 30; ++i)
            mouseMove(testCase, 350, 600 + 5 * i, 20);
        compare(testCase.topOf(sheet), 440);
        mouseRelease(testCase, 350, 750, Qt.LeftButton, Qt.NoModifier, 20);
        tryCompare(sheet.list, "moving", false);
        // on the part above the list the sheet moves
        mousePress(testCase, 350, 470);
        for (let i = 1; i <= 10; ++i)
            mouseMove(testCase, 350, 470 + 5 * i, 20);
        verify(testCase.topOf(sheet) > 460);
        mouseRelease(testCase, 350, 520, Qt.LeftButton, Qt.NoModifier, 200);
    }

    // A list that something other than Qt scrolls has interactive: false, and the sheet
    // does not compete with it: the list is longer than its room
    function test_listOfAnotherScroller() {
        const sheet = testCase.openSheet(listSheetComponent, {}) as ListSheet;
        sheet.list.interactive = false;
        verify(sheet.list.contentHeight > sheet.list.height);
        for (const contentY of [0, 100, sheet.list.contentHeight - sheet.list.height]) {
            sheet.list.contentY = contentY;
            mousePress(testCase, 350, 600);
            testCase.skipIfActivationLost();
            for (let i = 1; i <= 10; ++i)
                mouseMove(testCase, 350, 600 + 5 * i, 20);
            compare(testCase.topOf(sheet), 440, "mouse, at " + contentY);
            mouseRelease(testCase, 350, 650, Qt.LeftButton, Qt.NoModifier, 200);
            const touch = touchEvent(testCase);
            touch.press(0, testCase, 350, 600).commit();
            for (let i = 1; i <= 10; ++i) {
                wait(5);
                touch.move(0, testCase, 350, 600 + 10 * i).commit();
            }
            compare(testCase.topOf(sheet), 440, "finger, at " + contentY);
            touch.release(0, testCase, 350, 700).commit();
        }
        // with nothing to scroll the sheet moves
        sheet.list.model = 3;
        mousePress(testCase, 350, 520);
        for (let i = 1; i <= 10; ++i)
            mouseMove(testCase, 350, 520 + 5 * i, 20);
        verify(testCase.topOf(sheet) > 460);
        mouseRelease(testCase, 350, 570, Qt.LeftButton, Qt.NoModifier, 200);
    }

    // A list that has nothing to scroll does not keep the drag (the source's Scrollable
    // takes no drag then, flutter 3.47.9: widgets/scroll_physics.dart)
    function test_listWithoutScrolling() {
        const sheet = testCase.openSheet(listSheetComponent, {}) as ListSheet;
        sheet.list.model = 3;
        mousePress(testCase, 350, 520);
        testCase.skipIfActivationLost();
        for (let i = 1; i <= 10; ++i)
            mouseMove(testCase, 350, 520 + 5 * i, 20);
        verify(testCase.topOf(sheet) > 460);
        mouseRelease(testCase, 350, 570, Qt.LeftButton, Qt.NoModifier, 200);
    }

    // A tap on the content is the content's, and a drag that begins on it does not tap
    function test_contentTap() {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 400
        }) as Sheet;
        mouseClick(testCase, 350, 600);
        compare(sheet.presses, 1);
        testCase.drag(350, 500, 40, 4, 100);
        compare(sheet.presses, 1);
    }

    // While the sheet closes, the scrim and the sheet take no pointer: a press reaches
    // what lies below (flutter 3.47.9: widgets/routes.dart:2277-2281). The content here
    // has no input handler of its own: one would still take the press (BottomSheet.qml).
    function test_noPointerWhileClosing() {
        const below = createTemporaryObject(belowComponent, testCase.parent) as Below;
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 400,
            "tappable": false
        });
        sheet.close();
        mousePress(testCase, 350, 100);
        mouseRelease(testCase, 350, 100);
        mousePress(testCase, 350, 700);
        mouseRelease(testCase, 350, 700);
        compare(below.presses, 2);
        tryCompare(sheet, "visible", false);
    }

    // No drag while the sheet closes (bottom_sheet.dart:294, 311-313, 323-325)
    function test_noDragWhileClosing() {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 400
        });
        sheet.close();
        const top = testCase.topOf(sheet);
        testCase.drag(350, 700, -200, 10, 5);
        verify(testCase.topOf(sheet) >= top);
        tryCompare(sheet, "visible", false);
    }

    // Opened again after it closed, it opens as a new sheet
    function test_opensAgain() {
        const sheet = testCase.openSheet(sheetComponent, {
            "bodyHeight": 400
        });
        testCase.drag(350, 500, 240, 4, 100);
        tryCompare(sheet, "visible", false);
        sheet.open();
        tryCompare(sheet, "opened", true);
        compare(testCase.topOf(sheet), 400);
    }

    FrameAnimation {
        id: frames

        running: true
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
        id: belowComponent

        Below {}
    }

    Component {
        id: offsetHost

        Item {
            x: 80
            y: 120
            width: 100
            height: 100
        }
    }

    Component {
        id: dialogComponent

        Dialog {
            Theme.platform: Theme.MacOS
            title: "Title"
        }
    }

    Component {
        id: alertComponent

        AlertDialog {
            Theme.platform: Theme.MacOS
            title: "Title"
            content: "Supporting text"
        }
    }
}
