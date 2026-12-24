// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The StandardBottomSheet as the source's persistent bottom sheet, Scaffold.bottomSheet
// (scaffold.dart:2522-2577, 3500-3653, with BottomSheet, bottom_sheet.dart:375-459): its
// place and size in the room the page gives it, its surface, which presses it takes and
// which it leaves to the page, and a DraggableScrollableSheet as its content, whose size
// the surface follows.
//
// The window is 700 x 800, wider than the sheet's largest width.
TestCase {
    id: testCase

    name: "StandardBottomSheet"
    when: windowShown
    width: 700
    height: 800

    // A page as an app writes it: what lies below, and the sheet over it in the same room,
    // with content of a given implicit height
    component Page: Item {
        id: page

        property alias below: below
        property alias sheet: sheet
        property real bodyHeight: 200
        property int taps: 0

        anchors.fill: parent

        MouseArea {
            id: below

            property int presses: 0
            property int wheels: 0

            anchors.fill: parent
            onPressed: ++presses
            onWheel: ++wheels
        }

        StandardBottomSheet {
            id: sheet

            anchors.fill: parent
            Theme.platform: Theme.MacOS
            Theme.brightness: Theme.Light

            Rectangle {
                width: sheet.availableWidth
                implicitHeight: page.bodyHeight
                color: "transparent"

                TapHandler {
                    onTapped: ++page.taps
                }
            }
        }
    }

    // A page whose sheet holds a DraggableScrollableSheet, as Scaffold.bottomSheet does
    // (scaffold.dart:1743)
    component DraggablePage: Item {
        id: draggablePage

        property alias below: draggableBelow
        property alias sheet: standardSheet
        property alias draggable: draggable
        property int taps: 0

        anchors.fill: parent

        MouseArea {
            id: draggableBelow

            property int presses: 0

            anchors.fill: parent
            onPressed: ++presses
        }

        StandardBottomSheet {
            id: standardSheet

            anchors.fill: parent

            DraggableScrollableSheet {
                id: draggable

                expand: false
                initialChildSize: 0.25
                minChildSize: 0.25

                Rectangle {
                    width: draggable.availableWidth
                    height: draggable.availableHeight
                    color: "transparent"

                    TapHandler {
                        onTapped: ++draggablePage.taps
                    }
                }
            }
        }
    }

    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    // A press is the window's only while the application is the active one
    function skipIfActivationLost() {
        if (testCase.activationLost || Application.state !== Qt.ApplicationActive)
            skip("The application lost the activation during the press; rerun.");
    }

    function createPage(parent: Item, properties: var): Page {
        const page = createTemporaryObject(pageComponent, parent, properties) as Page;
        verify(page);
        return page;
    }

    function createDraggablePage(): DraggablePage {
        return testCase.createDraggablePageIn(testCase.parent);
    }

    function createDraggablePageIn(parent: Item): DraggablePage {
        const page = createTemporaryObject(draggablePageComponent, parent, {}) as DraggablePage;
        verify(page);
        return page;
    }

    // The box of an item in the window
    function box(item: Item): rect {
        return item.mapToItem(null, Qt.rect(0, 0, item.width, item.height));
    }

    function sameColor(a: color, b: color): bool {
        const step = 1 / 255 + 0.0001;
        return Math.abs(a.r - b.r) <= step && Math.abs(a.g - b.g) <= step && Math.abs(a.b - b.b) <= step && Math.abs(a.a - b.a) <= step;
    }

    function compareColor(actual: color, expected: color, what: string) {
        verify(sameColor(actual, expected), what + ": " + actual + ", expected " + expected);
    }

    function waitForFrames() {
        const from = frames.currentFrame;
        tryVerify(() => frames.currentFrame >= from + 2);
    }

    function sizeIs(sheet: DraggableScrollableSheet, size: real): bool {
        return Math.abs(sheet.size - size) < 1e-9;
    }

    function sizeBetween(sheet: DraggableScrollableSheet, low: real, high: real): bool {
        return sheet.size > low && sheet.size < high;
    }

    Component {
        id: pageComponent

        Page {}
    }

    Component {
        id: draggablePageComponent

        DraggablePage {}
    }

    Component {
        id: roomComponent

        Item {
            x: 20
            y: 50
            width: 400
            height: 600
        }
    }

    Component {
        id: tallRoomComponent

        Item {
            width: 700
            height: 700
        }
    }

    FrameAnimation {
        id: frames

        running: true
    }

    // The sheet is at most 640 wide (bottom_sheet_defaults_m3.g.dart:18), in the middle of
    // the room and on its bottom edge (bottom_sheet.dart:442-448, scaffold.dart:1258-1261),
    // as high as its content (scaffold.dart:1221-1222)
    function test_placeAndSize() {
        const page = testCase.createPage(testCase.parent, {});
        compare(testCase.box(page.sheet.background), Qt.rect(30, 600, 640, 200));
        compare(page.sheet.availableWidth, 640);
        compare(page.sheet.availableHeight, 200);
    }

    // constraints (bottom_sheet.dart:381-382, 442-448), of which maxWidth is the largest
    // width: the 640 of the defaults unless the app sets another, and none with Infinity
    function test_maxWidth() {
        const page = testCase.createPage(testCase.parent, {});
        compare(page.sheet.maxWidth, 640);
        page.sheet.maxWidth = Infinity;
        compare(testCase.box(page.sheet.background), Qt.rect(0, 600, 700, 200));
        compare(page.sheet.availableWidth, 700);
        page.sheet.maxWidth = 300;
        compare(testCase.box(page.sheet.background), Qt.rect(200, 600, 300, 200));
        compare(page.sheet.availableWidth, 300);
    }

    // A maxWidth below 0 or one that is no number gives a surface without a width, never one
    // of a negative width. The source has no such sheet: its ConstrainedBox asserts
    // constraints without a NaN and with no largest width below the smallest (flutter
    // 3.47.9: widgets/basic.dart:2879-2880, rendering/box.dart:560-581, 600-602).
    function test_maxWidthOutOfRange_data(): list<var> {
        return [
            {
                "tag": "negative",
                "maxWidth": -100
            },
            {
                "tag": "negative infinity",
                "maxWidth": -Infinity
            },
            {
                "tag": "not a number",
                "maxWidth": NaN
            }
        ];
    }

    function test_maxWidthOutOfRange(data: var) {
        const page = testCase.createPage(testCase.parent, {});
        failOnWarning(/.?/);
        page.sheet.maxWidth = 300;
        page.sheet.maxWidth = data.maxWidth;
        compare(page.sheet.background.width, 0);
        compare(page.sheet.availableWidth, 0);
        compare(testCase.box(page.sheet.background), Qt.rect(350, 600, 0, 200));
        page.sheet.maxWidth = 300;
        compare(page.sheet.background.width, 300);
    }

    // The room is what the page gives the sheet (scaffold.dart:1252-1257): a narrower one
    // is filled in its width
    function test_roomOfThePage() {
        const room = createTemporaryObject(roomComponent, testCase.parent) as Item;
        const page = testCase.createPage(room, {});
        compare(testCase.box(page.sheet.background), Qt.rect(20, 450, 400, 200));
        compare(page.sheet.availableWidth, 400);
    }

    // As high as the content and no higher than the room (scaffold.dart:1254)
    function test_height_data(): list<var> {
        return [
            {
                "tag": "content",
                "bodyHeight": 120,
                "height": 120
            },
            {
                "tag": "more than the room",
                "bodyHeight": 1000,
                "height": 800
            },
            {
                "tag": "nothing",
                "bodyHeight": 0,
                "height": 0
            }
        ];
    }

    function test_height(data: var) {
        const page = testCase.createPage(testCase.parent, {
            "bodyHeight": data.bodyHeight
        });
        compare(testCase.box(page.sheet.background), Qt.rect(30, 800 - data.height, 640, data.height));
        compare(page.sheet.availableHeight, data.height);
    }

    // The Material (bottom_sheet.dart:417-424): surfaceContainerLow, the upper corners 28,
    // no shadow (bottom_sheet_defaults_m3.g.dart:13-17, 25-31)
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
        const page = testCase.createPage(testCase.parent, {});
        page.sheet.Theme.brightness = data.dark ? Theme.Dark : Theme.Light;
        const surface = page.sheet.background as Rectangle;
        verify(surface);
        testCase.compareColor(surface.color, page.sheet.Theme.colorScheme.surfaceContainerLow, "color");
        compare(surface.topLeftRadius, 28);
        compare(surface.topRightRadius, 28);
        compare(surface.bottomLeftRadius, 0);
        compare(surface.bottomRightRadius, 0);
        for (const child of surface.children)
            verify(!(child instanceof ElevationShadow));
    }

    // shape (bottom_sheet.dart:390, 423), of which radius is the radius of the upper
    // corners: the 28 of the defaults (bottom_sheet_defaults_m3.g.dart:15-17) unless the app
    // sets another, and square corners with 0. The lower corners stay square.
    function test_radius() {
        const page = testCase.createPage(testCase.parent, {});
        const surface = page.sheet.background as Rectangle;
        verify(surface);
        compare(page.sheet.radius, 28);
        page.sheet.radius = 0;
        compare(surface.topLeftRadius, 0);
        compare(surface.topRightRadius, 0);
        compare(surface.bottomLeftRadius, 0);
        compare(surface.bottomRightRadius, 0);
        page.sheet.radius = 12;
        compare(surface.topLeftRadius, 12);
        compare(surface.topRightRadius, 12);
        compare(surface.bottomLeftRadius, 0);
        compare(surface.bottomRightRadius, 0);
    }

    function test_backgroundColor() {
        const page = testCase.createPage(testCase.parent, {});
        page.sheet.backgroundColor = "#123456";
        testCase.compareColor((page.sheet.background as Rectangle).color, "#123456", "color");
    }

    // Only the surface takes the pointer: the page beside it and above it stays usable, and
    // nothing under the surface is pressed or scrolled
    function test_pointer() {
        const page = testCase.createPage(testCase.parent, {});
        testCase.skipIfActivationLost();
        // beside the surface, which begins at 30
        mouseClick(testCase, 10, 700);
        compare(page.below.presses, 1);
        // above it
        mouseClick(testCase, 350, 300);
        compare(page.below.presses, 2);
        // on it
        mouseClick(testCase, 350, 700);
        compare(page.below.presses, 2);
        compare(page.taps, 1);
        mouseWheel(testCase, 350, 700, 0, -120);
        compare(page.below.wheels, 0);
        mouseWheel(testCase, 350, 300, 0, -120);
        compare(page.below.wheels, 1);
    }

    // A finger beside the surface is the page's too
    function test_touchBeside() {
        const page = testCase.createPage(testCase.parent, {});
        testCase.skipIfActivationLost();
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 350, 300).commit();
        touch.release(0, testCase, 350, 300).commit();
        compare(page.below.presses, 1);
        touch.press(0, testCase, 350, 700).commit();
        touch.release(0, testCase, 350, 700).commit();
        compare(page.below.presses, 1);
        compare(page.taps, 1);
    }

    // A DraggableScrollableSheet without expand has the room of the sheet as its room
    // (scaffold.dart:1252-1257; flutter 3.47.9: widgets/draggable_scrollable_sheet.dart:
    // 710-726), and the surface is as high as its size of the moment
    function test_draggableSheetInside() {
        const page = testCase.createDraggablePage();
        compare(testCase.box(page.sheet.background), Qt.rect(30, 600, 640, 200));
        compare(page.draggable.width, 640);
        compare(page.draggable.availableWidth, 640);
        compare(page.draggable.availableHeight, 200);
        compare(testCase.box(page.draggable), Qt.rect(30, 600, 640, 200));

        page.draggable.jumpTo(0.5);
        compare(testCase.box(page.sheet.background), Qt.rect(30, 400, 640, 400));
        compare(testCase.box(page.draggable), Qt.rect(30, 400, 640, 400));

        page.draggable.jumpTo(1.0);
        compare(testCase.box(page.sheet.background), Qt.rect(30, 0, 640, 800));
        compare(page.sheet.availableHeight, 800);
    }

    function test_draggableSheetAnimates() {
        const page = testCase.createDraggablePage();
        const draggable = page.draggable;
        draggable.animateTo(1.0, 300, Easings.linear);
        tryVerify(() => testCase.sizeBetween(draggable, 0.3, 1.0));
        // on its way the surface is where the sheet is
        const pixels = page.draggable.pixels;
        fuzzyCompare(page.sheet.background.height, pixels, 0.001);
        fuzzyCompare(testCase.box(page.sheet.background).y, 800 - pixels, 0.001);
        tryVerify(() => testCase.sizeIs(draggable, 1.0));
        compare(testCase.box(page.sheet.background), Qt.rect(30, 0, 640, 800));
    }

    // A finger drags the sheet inside, after 18 px (flutter 3.47.9: gestures/constants.dart:
    // 65), and the surface follows it; nothing below is pressed
    function test_draggableSheetTouchDrag() {
        const page = testCase.createDraggablePage();
        testCase.skipIfActivationLost();
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 350, 700).commit();
        const ys = [690, 670, 570, 520];
        // the move to 670 starts the drag
        const pixels = [200, 200, 300, 350];
        for (let i = 0; i < ys.length; ++i) {
            testCase.waitForFrames();
            touch.move(0, testCase, 350, ys[i]).commit();
            testCase.waitForFrames();
            fuzzyCompare(page.draggable.pixels, pixels[i], 0.001, "at " + ys[i]);
            fuzzyCompare(page.sheet.background.height, pixels[i], 0.001, "surface at " + ys[i]);
        }
        compare(testCase.box(page.sheet.background), Qt.rect(30, 450, 640, 350));
        wait(100);
        touch.release(0, testCase, 350, 520).commit();
        compare(page.below.presses, 0);
        compare(page.taps, 0);
    }

    // The Scaffold resets a sheet inside that is back at its initial size after it was
    // above it (persistentBottomSheetExtentChanged, scaffold.dart:2529-2546; flutter 3.47.9:
    // widgets/draggable_scrollable_sheet.dart:833-844): it counts as unchanged again and
    // follows a new initial size, as a page needs whose resting size is a share of a height
    // that changes
    function test_draggableSheetResetAtItsInitialSize() {
        const page = testCase.createDraggablePage();
        const draggable = page.draggable;
        draggable.animateTo(1.0, 50, Easings.linear);
        tryVerify(() => testCase.sizeIs(draggable, 1.0));
        // above its initial size a new one does not move it
        draggable.initialChildSize = 0.3;
        compare(draggable.size, 1.0);
        draggable.initialChildSize = 0.25;
        draggable.animateTo(0.25, 50, Easings.linear);
        tryVerify(() => testCase.sizeIs(draggable, 0.25));
        draggable.minChildSize = 0.2;
        draggable.initialChildSize = 0.2;
        compare(draggable.size, 0.2);
        fuzzyCompare(page.sheet.background.height, 160, 0.001);
    }

    // A sheet that comes back beside its initial size, within the tolerance and not on it,
    // is reset as well (scaffold.dart:2530, 2542-2544), and the reset, which runs while the
    // sheet tells its size, is the size it then has (flutter 3.47.9:
    // widgets/draggable_scrollable_sheet.dart:591-605, 833-844)
    function test_draggableSheetResetBesideItsInitialSize() {
        const page = testCase.createDraggablePage();
        const draggable = page.draggable;
        failOnWarning(/.?/);
        draggable.jumpTo(0.5);
        draggable.jumpTo(0.25 + 1e-12);
        compare(draggable.size, 0.25);
        compare(page.sheet.background.height, 200);
        // reset: it follows a new initial size
        draggable.minChildSize = 0.2;
        draggable.initialChildSize = 0.2;
        compare(draggable.size, 0.2);
    }

    // The snap that brings a dragged sheet back to its rest comes by in steps of pixels,
    // whose sum is the initial size only to a rounding (flutter 3.47.9:
    // widgets/draggable_scrollable_sheet.dart:572-584, 978-998): 0.1 of 700 px are
    // 70.00000000000001 px. The sheet ends exactly on its initial size, and reset.
    function test_draggableSheetSnapsBackToItsInitialSize() {
        const room = createTemporaryObject(tallRoomComponent, testCase.parent) as Item;
        const page = testCase.createDraggablePageIn(room);
        const draggable = page.draggable;
        draggable.minChildSize = 0.1;
        draggable.initialChildSize = 0.1;
        draggable.snap = true;
        compare(draggable.size, 0.1);
        testCase.skipIfActivationLost();
        failOnWarning(/.?/);
        const touch = touchEvent(testCase);
        // the room ends at 700, and the sheet is 70 high
        touch.press(0, testCase, 350, 680).commit();
        for (const y of [650, 620, 561, 503, 447]) {
            testCase.waitForFrames();
            touch.move(0, testCase, 350, y).commit();
        }
        testCase.waitForFrames();
        verify(draggable.size > 0.3);
        verify(draggable.size < 0.5);
        // a finger at rest: the nearer end, which is the initial size
        wait(100);
        touch.release(0, testCase, 350, 447).commit();
        tryVerify(() => testCase.sizeIs(draggable, 0.1));
        testCase.waitForFrames();
        compare(draggable.size, 0.1);
        draggable.initialChildSize = 0.2;
        compare(draggable.size, 0.2);
    }

    // A click on the content of the sheet inside is the content's
    function test_draggableSheetTap() {
        const page = testCase.createDraggablePage();
        testCase.skipIfActivationLost();
        mouseClick(testCase, 350, 700);
        compare(page.taps, 1);
        compare(page.below.presses, 0);
        mouseClick(testCase, 350, 500);
        compare(page.below.presses, 1);
    }
}
