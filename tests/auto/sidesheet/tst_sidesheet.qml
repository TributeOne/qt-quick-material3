// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtTest
import QtQuick.Templates as T
import Material3

// The SideSheet against its origins (docs/decisions/0025): mdc-android 1.14.0
// (lib/java/com/google/android/material/sidesheet/, "SS"), its drag helper (androidx
// customview 1.2.0, ViewDragHelper.java) and, for the layout inside the sheet, the Material
// site (m3.material.io/components/side-sheets/specs, read 2026-12-19). Here: the place, the
// size, the colors, the elevation and the shape of each variant, at both edges and in a
// mirrored layout, the detached margin, the coplanar sibling's margin, the scrim, a tap
// outside and Escape, the drag with its clamp and its release, the header and the actions
// with their paddings, and the keyboard. The moments of the motion are in
// tst_sidesheetanimation.cpp, on a clock of the test's own.
//
// The window is 700 x 800. A standard sheet lies in a room of 600 x 400 at (50, 100).
//
// Drags are given by the mouse with the delay between the moves of the test functions, whose
// times the velocity is computed from (Android's tracker, gesture/pointervelocity.h): 20 px
// every 10 ms is fast (2000 px/s), 2 px every 100 ms slow (none: the pointer counts as
// stopped after 40 ms).
TestCase {
    id: testCase

    name: "SideSheet"
    when: windowShown
    width: 700
    height: 800

    // The room of a standard sheet, with a body beside it that keeps the coplanar margin
    component Room: Item {
        id: room

        property alias sheet: roomSheet
        property alias body: body
        property alias before: before

        x: 50
        y: 100
        width: 600
        height: 400

        Button {
            id: before

            text: "before"
        }

        Item {
            id: body

            anchors.fill: parent
            // anchors are mirrored with the layout: the margin at the sheet's side is the
            // right one where the sheet's edge and the layout agree
            anchors.leftMargin: roomSheet.rightEdge === room.LayoutMirroring.enabled ? roomSheet.coplanarMargin : 0
            anchors.rightMargin: roomSheet.rightEdge !== room.LayoutMirroring.enabled ? roomSheet.coplanarMargin : 0
        }

        SideSheet {
            id: roomSheet

            Theme.platform: Theme.MacOS
            Theme.brightness: Theme.Light
        }
    }

    // A modal sheet, as an app writes it
    component Modal: SideSheet {
        Theme.platform: Theme.MacOS
        Theme.brightness: Theme.Light
        modal: true
    }

    // What lies below a modal sheet: counts presses
    component Below: MouseArea {
        property int presses: 0

        anchors.fill: parent
        onPressed: ++presses
    }

    // A list under a standard sheet: counts its presses
    component ListRoom: Item {
        id: listRoom

        property alias sheet: listSheet
        property alias list: list
        property int presses: 0

        x: 50
        y: 100
        width: 600
        height: 400

        ListView {
            id: list

            anchors.fill: parent
            model: 40
            delegate: MouseArea {
                required property int index

                width: ListView.view.width
                height: 48
                hoverEnabled: true
                onPressed: ++listRoom.presses
            }
        }

        SideSheet {
            id: listSheet

            Theme.platform: Theme.MacOS
            Theme.brightness: Theme.Light
        }
    }

    // A modal sheet in an item that the test moves
    component Holder: Item {
        property alias sheet: holderSheet

        width: 700
        height: 800

        Modal {
            id: holderSheet
        }
    }

    // The content of a modal sheet as an app writes it, in a component of its own: made
    // outside the sheet's popup and moved into it
    component Filters: Column {
        property alias label: filtersLabel

        width: 200

        Label {
            id: filtersLabel

            text: "Downloaded"
        }
    }

    // A dark item in a light window, with a modal sheet whose content and action are made
    // outside its popup
    component ThemedScene: ApplicationWindow {
        property alias inner: innerItem
        property alias sheet: themedSheet
        property alias filters: themedFilters
        property alias apply: applyButton

        width: 400
        height: 700
        visible: true
        Theme.brightness: Theme.Light

        Item {
            id: innerItem

            anchors.fill: parent
            Theme.brightness: Theme.Dark

            SideSheet {
                id: themedSheet

                modal: true
                headline: "Filters"
                actions: [
                    FilledButton {
                        id: applyButton

                        text: "Apply"
                    }
                ]

                Filters {
                    id: themedFilters
                }
            }
        }
    }

    Component {
        id: themedSceneComponent

        ThemedScene {}
    }

    Component {
        id: listRoomComponent

        ListRoom {}
    }

    Component {
        id: holderComponent

        Holder {}
    }

    Component {
        id: roomComponent

        Room {}
    }

    Component {
        id: modalComponent

        Modal {}
    }

    Component {
        id: belowComponent

        Below {}
    }

    Component {
        id: actionComponent

        TextButton {
            text: "Save"
        }
    }

    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createRoom(properties: var, mirrored: bool): Room {
        // in the window's item: the test case itself is not visible
        const room = createTemporaryObject(roomComponent, testCase.parent) as Room;
        verify(room);
        room.LayoutMirroring.enabled = mirrored;
        room.LayoutMirroring.childrenInherit = true;
        for (const key in properties)
            room.sheet[key] = properties[key];
        return room;
    }

    function openRoom(properties: var, mirrored: bool): Room {
        const room = testCase.createRoom(properties, mirrored);
        room.sheet.open();
        tryCompare(room.sheet, "sheetState", SideSheet.Expanded);
        return room;
    }

    function openModal(properties: var): SideSheet {
        const sheet = createTemporaryObject(modalComponent, testCase, properties) as SideSheet;
        verify(sheet);
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        tryVerify(() => testCase.isOpened(sheet));
        return sheet;
    }

    function isOpened(sheet: SideSheet): bool {
        return sheet.popup.opened;
    }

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

    function compareRadii(surface: Rectangle, expected: var) {
        compare(surface.topLeftRadius, expected[0], "top left");
        compare(surface.topRightRadius, expected[1], "top right");
        compare(surface.bottomLeftRadius, expected[2], "bottom left");
        compare(surface.bottomRightRadius, expected[3], "bottom right");
    }

    // The scrim of an open popup: the item Qt Quick Controls puts below it in the overlay
    function barrierOf(popup: T.Popup): Rectangle {
        const overlay = popup.T.Overlay.overlay;
        for (let i = 0; i < overlay.children.length; ++i) {
            const child = overlay.children[i] as DialogBarrier;
            if (child && child.dialog === popup)
                return child;
        }
        return null;
    }

    // Drags with the mouse from (x, y) of the window by dx: one move past the slop, which
    // begins the drag and is not counted, then steps of step pixels every delay milliseconds;
    // the release follows after the same delay. Ends with the button held when hold.
    function drag(x: real, y: real, dx: real, step: real, delay: int, hold: bool) {
        mousePress(testCase, x, y);
        testCase.skipIfActivationLost();
        const start = x + Math.sign(dx) * 10;
        mouseMove(testCase, start, y, delay);
        const steps = Math.round(Math.abs(dx) / step);
        for (let i = 1; i <= steps; ++i)
            mouseMove(testCase, start + Math.sign(dx) * step * i, y, delay);
        if (!hold)
            mouseRelease(testCase, start + Math.sign(dx) * step * steps, y, Qt.LeftButton, Qt.NoModifier, delay);
    }

    // The standard sheet starts hidden (SS/SideSheetBehavior.java:112-114) and draws nothing
    function test_startsHidden() {
        const room = testCase.createRoom({}, false);
        compare(room.sheet.sheetState, SideSheet.Hidden);
        compare(room.sheet.progress, 0);
        verify(!room.sheet.background.visible);
        compare(room.sheet.coplanarMargin, 0);
    }

    // The place and the shape of each variant of the standard sheet: 256 wide (SS/res/values/
    // tokens.xml:30), at the end edge by default (SS/res/values/styles.xml:27), the whole
    // height, square when docked (tokens.xml:28), 16 from every side with all corners 16 when
    // detached (dimens.xml:19, tokens.xml:29); surface, no elevation (tokens.xml:25, 27)
    function test_standard_data(): list<var> {
        return [
            {
                "tag": "end",
                "properties": {},
                "mirrored": false,
                "box": [394, 100, 256, 400],
                "radii": [0, 0, 0, 0]
            },
            {
                "tag": "end, detached",
                "properties": {
                    "detached": true
                },
                "mirrored": false,
                "box": [378, 116, 256, 368],
                "radii": [16, 16, 16, 16]
            },
            {
                "tag": "end, mirrored",
                "properties": {},
                "mirrored": true,
                "box": [50, 100, 256, 400],
                "radii": [0, 0, 0, 0]
            },
            {
                "tag": "end, detached, mirrored",
                "properties": {
                    "detached": true
                },
                "mirrored": true,
                "box": [66, 116, 256, 368],
                "radii": [16, 16, 16, 16]
            },
            {
                "tag": "start",
                "properties": {
                    "sheetEdge": SideSheet.StartEdge
                },
                "mirrored": false,
                "box": [50, 100, 256, 400],
                "radii": [0, 0, 0, 0]
            },
            {
                "tag": "start, mirrored",
                "properties": {
                    "sheetEdge": SideSheet.StartEdge
                },
                "mirrored": true,
                "box": [394, 100, 256, 400],
                "radii": [0, 0, 0, 0]
            },
            {
                "tag": "left, mirrored",
                "properties": {
                    "sheetEdge": SideSheet.LeftEdge
                },
                "mirrored": true,
                "box": [50, 100, 256, 400],
                "radii": [0, 0, 0, 0]
            },
            {
                "tag": "right",
                "properties": {
                    "sheetEdge": SideSheet.RightEdge
                },
                "mirrored": false,
                "box": [394, 100, 256, 400],
                "radii": [0, 0, 0, 0]
            },
            {
                "tag": "width 320",
                "properties": {
                    "width": 320
                },
                "mirrored": false,
                "box": [330, 100, 320, 400],
                "radii": [0, 0, 0, 0]
            },
            {
                // the site's largest width
                "tag": "width 500",
                "properties": {
                    "width": 500
                },
                "mirrored": false,
                "box": [250, 100, 400, 400],
                "radii": [0, 0, 0, 0]
            }
        ];
    }

    function test_standard(data: var) {
        const room = testCase.openRoom(data.properties, data.mirrored);
        const sheet = room.sheet;
        testCase.compareBox(testCase.box(sheet.background), data.box, 0.001, "sheet");
        testCase.compareRadii(sheet.background as Rectangle, data.radii);
        testCase.compareColor((sheet.background as Rectangle).color, sheet.Theme.colorScheme.surface, "color");
        compare(sheet.elevation, 0);
        compare(sheet.progress, 1);
    }

    // The modal sheet: surfaceContainerLow, the elevation 1, the corners 16 on its inner side
    // only (SS/res/values/tokens.xml:24, 26, 31-33); detached 16 all round with a margin of 16
    function test_modal_data(): list<var> {
        return [
            {
                "tag": "end",
                "properties": {},
                "box": [444, 0, 256, 800],
                "radii": [16, 0, 16, 0]
            },
            {
                "tag": "start",
                "properties": {
                    "sheetEdge": SideSheet.StartEdge
                },
                "box": [0, 0, 256, 800],
                "radii": [0, 16, 0, 16]
            },
            {
                "tag": "end, detached",
                "properties": {
                    "detached": true
                },
                "box": [428, 16, 256, 768],
                "radii": [16, 16, 16, 16]
            },
            {
                "tag": "start, detached",
                "properties": {
                    "sheetEdge": SideSheet.LeftEdge,
                    "detached": true
                },
                "box": [16, 16, 256, 768],
                "radii": [16, 16, 16, 16]
            }
        ];
    }

    function test_modal(data: var) {
        const sheet = testCase.openModal(data.properties);
        testCase.compareBox(testCase.box(sheet.background), data.box, 0.001, "sheet");
        testCase.compareRadii(sheet.background as Rectangle, data.radii);
        testCase.compareColor((sheet.background as Rectangle).color, sheet.Theme.colorScheme.surfaceContainerLow, "color");
        compare(sheet.elevation, 1);
    }

    // A mirrored layout puts the modal sheet at the left edge with its corners on the right
    function test_modalMirrored() {
        const sheet = createTemporaryObject(modalComponent, testCase) as SideSheet;
        verify(sheet);
        sheet.LayoutMirroring.enabled = true;
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        tryVerify(() => testCase.isOpened(sheet));
        testCase.compareBox(testCase.box(sheet.background), [0, 0, 256, 800], 0.001, "sheet");
        testCase.compareRadii(sheet.background as Rectangle, [0, 16, 0, 16]);
    }

    function test_backgroundColor() {
        const room = testCase.openRoom({
            "backgroundColor": "#ff0000"
        }, false);
        testCase.compareColor((room.sheet.background as Rectangle).color, "#ff0000", "color");
    }

    // The coplanar sibling's margin follows the sheet: the parent's width less the sheet's
    // left (SS/RightSheetDelegate.java:95-104); only for a standard sheet with coplanar
    function test_coplanar_data(): list<var> {
        return [
            {
                "tag": "docked",
                "properties": {
                    "coplanar": true
                },
                "mirrored": false,
                "margin": 256,
                "body": [50, 100, 344, 400]
            },
            {
                "tag": "detached",
                "properties": {
                    "coplanar": true,
                    "detached": true
                },
                "mirrored": false,
                "margin": 272,
                "body": [50, 100, 328, 400]
            },
            {
                "tag": "mirrored",
                "properties": {
                    "coplanar": true
                },
                "mirrored": true,
                "margin": 256,
                "body": [306, 100, 344, 400]
            },
            {
                "tag": "not coplanar",
                "properties": {},
                "mirrored": false,
                "margin": 0,
                "body": [50, 100, 600, 400]
            }
        ];
    }

    function test_coplanar(data: var) {
        const room = testCase.openRoom(data.properties, data.mirrored);
        compare(room.sheet.coplanarMargin, data.margin);
        testCase.compareBox(testCase.box(room.body), data.body, 0.001, "body");
        room.sheet.close();
        tryCompare(room.sheet, "sheetState", SideSheet.Hidden);
        compare(room.sheet.coplanarMargin, 0);
    }

    // The scrim: the color scheme's scrim at 32 % (SS/res/values/themes_base.xml:32; mdc-android:
    // .../dialog/res/values/tokens.xml:34), its share the sheet's progress
    function test_scrim() {
        const sheet = testCase.openModal({});
        const barrier = testCase.barrierOf(sheet.popup);
        verify(barrier);
        const scrim = sheet.Theme.colorScheme.scrim;
        testCase.compareColor(sheet.barrierColor, Qt.rgba(scrim.r, scrim.g, scrim.b, 0.32), "barrierColor");
        testCase.compareColor(barrier.color, Qt.rgba(scrim.r, scrim.g, scrim.b, 0.32), "barrier");
        // dragged by 64 toward the edge: the progress 0.75
        testCase.drag(500, 400, 64, 2, 100, true);
        fuzzyCompare(sheet.progress, 0.75, 0.0001);
        testCase.compareColor(barrier.color, Qt.rgba(scrim.r, scrim.g, scrim.b, 0.32 * 0.75), "barrier dragged");
        mouseRelease(testCase, 574, 400, Qt.LeftButton, Qt.NoModifier, 100);
        tryCompare(sheet, "progress", 1);
    }

    // A tap outside closes the modal sheet, and Escape does (SS/SheetDialog.java:66-67);
    // nothing below gets the press. closePolicy can keep them from it.
    function test_closePolicy_data(): list<var> {
        return [
            {
                "tag": "default",
                "policy": -1
            },
            {
                "tag": "no auto close",
                "policy": T.Popup.NoAutoClose
            }
        ];
    }

    function test_closePolicy(data: var) {
        const below = createTemporaryObject(belowComponent, testCase.parent) as Below;
        const sheet = testCase.openModal(data.policy < 0 ? {} : {
            "closePolicy": data.policy
        });
        const closed = createTemporaryObject(spyComponent, testCase, {
            "target": sheet,
            "signalName": "closed"
        }) as SignalSpy;
        mouseClick(testCase, 100, 400);
        compare(below.presses, 0);
        if (data.policy < 0) {
            tryCompare(sheet, "sheetState", SideSheet.Hidden);
            compare(closed.count, 1);
            sheet.open();
            tryVerify(() => testCase.isOpened(sheet));
            keyClick(Qt.Key_Escape);
            tryCompare(sheet, "sheetState", SideSheet.Hidden);
            return;
        }
        wait(400);
        compare(sheet.sheetState, SideSheet.Expanded);
        keyClick(Qt.Key_Escape);
        wait(400);
        compare(sheet.sheetState, SideSheet.Expanded);
    }

    Component {
        id: spyComponent

        SignalSpy {}
    }

    // A drag moves the sheet by what the pointer moves (SS/SideSheetBehavior.java:837-843),
    // and not past expanded or hidden (SS/RightSheetDelegate.java:127-135)
    function test_dragFollowsAndClamps() {
        const room = testCase.openRoom({
            "coplanar": true
        }, false);
        const sheet = room.sheet;
        testCase.drag(500, 300, 64, 2, 100, true);
        compare(sheet.sheetState, SideSheet.Dragging);
        fuzzyCompare(sheet.progress, 0.75, 0.0001);
        fuzzyCompare(testCase.box(sheet.background).x, 394 + 64, 0.0001, "left");
        fuzzyCompare(sheet.coplanarMargin, 192, 0.0001, "coplanar margin");
        // past expanded: stays there
        for (let x = 572; x >= 300; x -= 20)
            mouseMove(testCase, x, 300, 100);
        compare(sheet.progress, 1);
        compare(testCase.box(sheet.background).x, 394);
        // past hidden: stays there
        for (let x = 300; x <= 700; x += 20)
            mouseMove(testCase, x, 300, 100);
        compare(sheet.progress, 0);
        mouseRelease(testCase, 700, 300, Qt.LeftButton, Qt.NoModifier, 100);
        tryCompare(sheet, "sheetState", SideSheet.Hidden);
    }

    // The drag begins after the style's slops, as the bottom sheet's: more than 1 px with a
    // mouse (flutter 3.47.9: gestures/constants.dart:103), more than 18 px with a finger
    // (gestures/constants.dart:65), not after Android's 8 dp
    function test_slop() {
        const room = testCase.openRoom({}, false);
        const sheet = room.sheet;
        mousePress(testCase, 500, 300);
        testCase.skipIfActivationLost();
        mouseMove(testCase, 504, 300, 100);
        compare(sheet.sheetState, SideSheet.Dragging, "mouse after 4");
        mouseRelease(testCase, 504, 300, Qt.LeftButton, Qt.NoModifier, 100);
        tryCompare(sheet, "sheetState", SideSheet.Expanded);

        const touch = touchEvent(testCase);
        touch.press(0, testCase, 500, 300).commit();
        touch.move(0, testCase, 512, 300).commit();
        // the handler decides when the events are delivered
        wait(50);
        compare(sheet.sheetState, SideSheet.Expanded, "finger after 12");
        touch.move(0, testCase, 520, 300).commit();
        tryCompare(sheet, "sheetState", SideSheet.Dragging);
        touch.release(0, testCase, 520, 300).commit();
    }

    // The release (SS/SideSheetBehavior.java:855-885): toward the outside expanded; a fast
    // swipe toward the edge hidden; slowly, the side of the middle
    function test_release_data(): list<var> {
        return [
            {
                "tag": "slow, before the middle",
                "dx": 64,
                "step": 2,
                "delay": 100,
                "expands": true
            },
            {
                "tag": "slow, past the middle",
                "dx": 160,
                "step": 2,
                "delay": 100,
                "expands": false
            },
            {
                "tag": "fast toward the edge",
                "dx": 60,
                "step": 20,
                "delay": 10,
                "expands": false
            },
            {
                "tag": "fast outward",
                "dx": -60,
                "step": 20,
                "delay": 10,
                "expands": true
            }
        ];
    }

    function test_release(data: var) {
        for (const mirrored of [false, true]) {
            const room = testCase.openRoom({}, mirrored);
            const sheet = room.sheet;
            const toEdge = mirrored ? -1 : 1;
            const x = mirrored ? 200 : 500;
            if (data.dx > 0) {
                testCase.drag(x, 300, toEdge * data.dx, data.step, data.delay, false);
            } else {
                // slowly toward the edge first, so that the fast drag back has room, in one
                // drag
                testCase.drag(x, 300, toEdge * 100, 2, 100, true);
                const from = x + toEdge * 110;
                const steps = Math.round(-data.dx / data.step);
                for (let i = 1; i <= steps; ++i)
                    mouseMove(testCase, from - toEdge * data.step * i, 300, data.delay);
                mouseRelease(testCase, from - toEdge * data.step * steps, 300, Qt.LeftButton, Qt.NoModifier, data.delay);
            }
            tryCompare(sheet, "sheetState", data.expands ? SideSheet.Expanded : SideSheet.Hidden);
            compare(sheet.progress, data.expands ? 1 : 0, mirrored ? "mirrored" : "");
            room.destroy();
            wait(0);
        }
    }

    // draggable false: a drag does nothing
    function test_notDraggable() {
        const room = testCase.openRoom({
            "draggable": false
        }, false);
        testCase.drag(500, 300, 160, 2, 100, false);
        wait(100);
        compare(room.sheet.sheetState, SideSheet.Expanded);
        compare(room.sheet.progress, 1);
    }

    // A modal sheet dragged away closes
    function test_modalDraggedAway() {
        const sheet = testCase.openModal({});
        testCase.drag(500, 400, 160, 2, 100, false);
        tryCompare(sheet, "sheetState", SideSheet.Hidden);
        tryVerify(() => !testCase.isOpened(sheet));
        verify(!sheet.popup.visible);
    }

    // The header (the site): the headline in titleLarge and onSurfaceVariant 24 from the
    // sheet's start, the close button 24 from its end, 12 between them; with a back button
    // the start padding is 16
    function test_header_data(): list<var> {
        return [
            {
                "tag": "headline",
                "back": false,
                "mirrored": false
            },
            {
                "tag": "headline and back",
                "back": true,
                "mirrored": false
            },
            {
                "tag": "mirrored",
                "back": true,
                "mirrored": true
            }
        ];
    }

    function test_header(data: var) {
        const room = testCase.openRoom({
            "headline": "Title",
            "showBackButton": data.back
        }, data.mirrored);
        const sheet = room.sheet;
        const surface = testCase.box(sheet.background);
        const headline = testCase.box(sheet.headlineItem);
        const close = testCase.box(sheet.closeButtonItem);
        const label = sheet.headlineItem as Label;
        compare(label.text, "Title");
        compare(label.font.pixelSize, sheet.Theme.textTheme.titleLarge.font.pixelSize);
        compare(label.font.weight, sheet.Theme.textTheme.titleLarge.font.weight);
        compare(label.lineHeight, sheet.Theme.textTheme.titleLarge.pixelLineHeight);
        testCase.compareColor(label.color, sheet.Theme.colorScheme.onSurfaceVariant, "headline");
        const start = data.back ? 16 + sheet.backButtonItem.width + 12 : 24;
        if (data.mirrored) {
            fuzzyCompare(surface.x + surface.width - headline.x - headline.width, start, 0.001, "headline start");
            fuzzyCompare(close.x - surface.x, 24, 0.001, "close end");
            fuzzyCompare(headline.x - close.x - close.width, 12, 0.001, "between");
        } else {
            fuzzyCompare(headline.x - surface.x, start, 0.001, "headline start");
            fuzzyCompare(surface.x + surface.width - close.x - close.width, 24, 0.001, "close end");
            fuzzyCompare(close.x - headline.x - headline.width, 12, 0.001, "between");
        }
        if (data.back) {
            const back = testCase.box(sheet.backButtonItem);
            fuzzyCompare(data.mirrored ? surface.x + surface.width - back.x - back.width : back.x - surface.x, 16, 0.001, "back start");
        } else {
            compare(sheet.backButtonItem, null);
        }
        // the content below the header, inside the paddings of 24
        compare(sheet.availableWidth, 256 - 48);
        fuzzyCompare(testCase.box(sheet.contentItem).y, Math.max(headline.y + headline.height, close.y + close.height), 0.001, "content");
    }

    function test_noHeader() {
        const room = testCase.openRoom({}, false);
        compare(room.sheet.headlineItem, null);
        compare(room.sheet.closeButtonItem, null);
        compare(room.sheet.actionsItem, null);
        compare(testCase.box(room.sheet.contentItem).y, 100);
        compare(room.sheet.availableHeight, 400);
    }

    // The close button closes the sheet; the back button says it was clicked
    function test_buttons() {
        const room = testCase.openRoom({
            "headline": "Title",
            "showBackButton": true
        }, false);
        const sheet = room.sheet;
        const back = createTemporaryObject(spyComponent, testCase, {
            "target": sheet,
            "signalName": "backClicked"
        }) as SignalSpy;
        mouseClick(sheet.backButtonItem);
        compare(back.count, 1);
        compare(sheet.sheetState, SideSheet.Expanded);
        mouseClick(sheet.closeButtonItem);
        tryCompare(sheet, "sheetState", SideSheet.Hidden);
    }

    // The bottom actions (the site): a bar 72 high at the bottom, the buttons 16 below its
    // top, from the sheet's start padding 24, 8 between them (dialog.dart:899)
    function test_actions() {
        const room = testCase.createRoom({}, false);
        const sheet = room.sheet;
        const save = actionComponent.createObject(testCase, {
            "text": "Save"
        }) as TextButton;
        const cancel = actionComponent.createObject(testCase, {
            "text": "Cancel"
        }) as TextButton;
        sheet.actions = [save, cancel];
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        // the row places its items when it is polished, once the sheet is shown
        verify(waitForPolish(sheet.actionsItem));
        const surface = testCase.box(sheet.background);
        const bar = testCase.box(sheet.actionsItem);
        fuzzyCompare(bar.x - surface.x, 24, 0.001, "start");
        fuzzyCompare(bar.y, surface.y + surface.height - 72 + 16, 0.001, "top");
        fuzzyCompare(testCase.box(save).x - surface.x, 24, 0.001, "first");
        fuzzyCompare(testCase.box(cancel).x - testCase.box(save).x - save.width, 8, 0.001, "between");
        compare(sheet.availableHeight, 400 - 72);
        save.destroy();
        cancel.destroy();
    }

    // The keys: the Tab chain, the focus while the modal sheet is open and after it closed,
    // are in tst_sidesheetkeyboard.cpp, which sets the system's Tab behavior for its test.

    function spiesOf(sheet: SideSheet): var {
        return {
            "opened": createTemporaryObject(spyComponent, testCase, {
                "target": sheet,
                "signalName": "opened"
            }) as SignalSpy,
            "closed": createTemporaryObject(spyComponent, testCase, {
                "target": sheet,
                "signalName": "closed"
            }) as SignalSpy
        };
    }

    // Waits until the sheet's first events are done: open() and close() slide from then on
    function waitForReady() {
        wait(50);
    }

    // The standard sheet takes the pointer from what lies under it, as BottomAppBar does: a
    // tap, the wheel, a drag along it and the hover of a mouse on its surface leave the list
    // below alone, which beside the sheet gets them
    function test_standardTakesThePointer() {
        const room = createTemporaryObject(listRoomComponent, testCase.parent) as ListRoom;
        verify(room);
        room.sheet.open();
        tryCompare(room.sheet, "sheetState", SideSheet.Expanded);
        mouseMove(testCase, 550, 300);
        const row = room.list.itemAt(500, 200) as MouseArea;
        verify(row);
        verify(!row.containsMouse, "hovered under the sheet");
        mouseClick(testCase, 550, 300);
        compare(room.presses, 0, "pressed under the sheet");
        mouseWheel(testCase, 550, 300, 0, -240);
        wait(100);
        compare(room.list.contentY, 0, "scrolled by the wheel");
        mousePress(testCase, 550, 350);
        for (let y = 340; y >= 200; y -= 10)
            mouseMove(testCase, 550, y, 10);
        mouseRelease(testCase, 550, 200, Qt.LeftButton, Qt.NoModifier, 10);
        wait(100);
        compare(room.list.contentY, 0, "scrolled by a drag");
        compare(room.sheet.sheetState, SideSheet.Expanded);
        mouseClick(testCase, 150, 300);
        compare(room.presses, 1, "beside the sheet");
    }

    // The kind changes while the sheet is open, as an app does by the window's width: the
    // sheet stays open in the other kind without a slide, no popup or scrim is left, and
    // opened() and closed() are not emitted for it
    function test_kindChangesWhileOpen_data(): list<var> {
        return [
            {
                "tag": "standard to modal",
                "from": false,
                "box": [394, 100, 256, 400],
                "to": [444, 0, 256, 800]
            },
            {
                "tag": "modal to standard",
                "from": true,
                "box": [444, 0, 256, 800],
                "to": [394, 100, 256, 400]
            }
        ];
    }

    function test_kindChangesWhileOpen(data: var) {
        const room = testCase.createRoom({
            "modal": data.from
        }, false);
        const sheet = room.sheet;
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        tryVerify(() => testCase.isSettledOpen(sheet));
        testCase.compareBox(testCase.box(sheet.background), data.box, 0.001, "before");
        const spies = testCase.spiesOf(sheet);
        sheet.modal = !data.from;
        compare(sheet.progress, 1);
        compare(sheet.sheetState, SideSheet.Expanded);
        tryVerify(() => testCase.isSettledOpen(sheet));
        wait(300);
        compare(sheet.progress, 1, "no slide");
        compare(sheet.sheetState, SideSheet.Expanded);
        testCase.compareBox(testCase.box(sheet.background), data.to, 0.001, "after");
        compare(sheet.popup.visible, !data.from, "the popup");
        compare(testCase.barrierOf(sheet.popup) !== null, !data.from, "the scrim");
        compare(spies.opened.count, 0, "opened()");
        compare(spies.closed.count, 0, "closed()");
        // and it closes in its new kind
        sheet.close();
        tryCompare(sheet, "sheetState", SideSheet.Hidden);
        tryVerify(() => !sheet.popup.visible);
        compare(sheet.progress, 0);
        compare(spies.closed.count, 1);
    }

    // Whether the sheet is open and at rest in its kind: a modal one with its popup opened
    function isSettledOpen(sheet: SideSheet): bool {
        return sheet.sheetState === SideSheet.Expanded && sheet.progress === 1 && (!sheet.modal || sheet.popup.opened);
    }

    // The kind changes while the sheet slides open: it goes on to open in the new kind, and
    // opened() comes once, when it is there
    function test_kindChangesWhileSliding_data(): list<var> {
        return [
            {
                "tag": "standard to modal",
                "from": false
            },
            {
                "tag": "modal to standard",
                "from": true
            }
        ];
    }

    function test_kindChangesWhileSliding(data: var) {
        const room = testCase.createRoom({
            "modal": data.from
        }, false);
        const sheet = room.sheet;
        testCase.waitForReady();
        const spies = testCase.spiesOf(sheet);
        sheet.open();
        wait(80);
        verify(sheet.progress > 0 && sheet.progress < 1, "sliding: " + sheet.progress);
        sheet.modal = !data.from;
        tryVerify(() => testCase.isSettledOpen(sheet));
        compare(sheet.popup.visible, !data.from, "the popup");
        compare(testCase.barrierOf(sheet.popup) !== null, !data.from, "the scrim");
        compare(spies.opened.count, 1, "opened()");
        compare(spies.closed.count, 0, "closed()");
    }

    // The kind changes while the sheet is dragged: it stays where it is and settles in the new
    // kind
    function test_kindChangesWhileDragging_data(): list<var> {
        return [
            {
                "tag": "standard to modal",
                "from": false,
                "y": 300
            },
            {
                "tag": "modal to standard",
                "from": true,
                "y": 400
            }
        ];
    }

    function test_kindChangesWhileDragging(data: var) {
        const room = testCase.createRoom({
            "modal": data.from
        }, false);
        const sheet = room.sheet;
        sheet.open();
        tryVerify(() => testCase.isSettledOpen(sheet));
        const spies = testCase.spiesOf(sheet);
        testCase.drag(data.from ? 550 : 500, data.y, 64, 2, 100, true);
        fuzzyCompare(sheet.progress, 0.75, 0.0001);
        sheet.modal = !data.from;
        fuzzyCompare(sheet.progress, 0.75, 0.0001, "no jump");
        mouseRelease(testCase, (data.from ? 550 : 500) + 74, data.y, Qt.LeftButton, Qt.NoModifier, 100);
        tryVerify(() => testCase.isSettledOpen(sheet));
        compare(sheet.popup.visible, !data.from, "the popup");
        compare(testCase.barrierOf(sheet.popup) !== null, !data.from, "the scrim");
        compare(spies.opened.count, 0, "opened()");
        compare(spies.closed.count, 0, "closed()");
    }

    // A hidden sheet that changes its kind stays hidden
    function test_kindChangesWhileHidden() {
        const room = testCase.createRoom({}, false);
        const sheet = room.sheet;
        testCase.waitForReady();
        sheet.modal = true;
        wait(100);
        verify(!sheet.popup.visible);
        compare(sheet.sheetState, SideSheet.Hidden);
        sheet.modal = false;
        wait(100);
        compare(sheet.sheetState, SideSheet.Hidden);
        verify(!sheet.background.visible);
    }

    // The modal sheet keeps its place at the window's edge when its parent moves, before it
    // opens and while it is open
    function test_movedParent() {
        const holder = createTemporaryObject(holderComponent, testCase.parent) as Holder;
        verify(holder);
        testCase.waitForReady();
        holder.x = 100;
        holder.y = 30;
        holder.sheet.open();
        tryVerify(() => testCase.isSettledOpen(holder.sheet));
        testCase.compareBox(testCase.box(holder.sheet.background), [444, 0, 256, 800], 0.001, "moved before");
        holder.x = -40;
        holder.y = 0;
        wait(50);
        testCase.compareBox(testCase.box(holder.sheet.background), [444, 0, 256, 800], 0.001, "moved while open");
    }

    // Escape and close() while the modal sheet is dragged close it: it slides out from where
    // it is and does not go back first
    function test_modalClosedWhileDragging_data(): list<var> {
        return [
            {
                "tag": "Escape",
                "escape": true
            },
            {
                "tag": "close()",
                "escape": false
            }
        ];
    }

    function test_modalClosedWhileDragging(data: var) {
        const sheet = testCase.openModal({});
        testCase.drag(500, 400, 64, 2, 100, true);
        fuzzyCompare(sheet.progress, 0.75, 0.0001);
        if (data.escape)
            keyClick(Qt.Key_Escape);
        else
            sheet.close();
        let highest = sheet.progress;
        for (let i = 0; i < 10; ++i) {
            wait(20);
            highest = Math.max(highest, sheet.progress);
        }
        verify(highest <= 0.75 + 0.0001, "went back to " + highest);
        mouseRelease(testCase, 574, 400, Qt.LeftButton, Qt.NoModifier, 100);
        tryCompare(sheet, "sheetState", SideSheet.Hidden);
        tryVerify(() => !sheet.popup.visible);
        compare(sheet.progress, 0);
    }

    // open() and close() while the standard sheet is dragged win over the drag
    function test_standardToldWhileDragging_data(): list<var> {
        return [
            {
                "tag": "close()",
                "dx": 64,
                "expanded": false
            },
            {
                "tag": "open()",
                "dx": 160,
                "expanded": true
            }
        ];
    }

    function test_standardToldWhileDragging(data: var) {
        const room = testCase.createRoom({}, false);
        const sheet = room.sheet;
        testCase.waitForReady();
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        testCase.drag(500, 300, data.dx, 2, 100, true);
        compare(sheet.sheetState, SideSheet.Dragging);
        if (data.expanded)
            sheet.open();
        else
            sheet.close();
        // the pointer goes on moving the other way and is lifted at once
        const x = 510 + data.dx;
        mouseMove(testCase, data.expanded ? x + 20 : x - 40, 300, 10);
        mouseRelease(testCase, data.expanded ? x + 20 : x - 40, 300, Qt.LeftButton, Qt.NoModifier, 0);
        tryCompare(sheet, "sheetState", data.expanded ? SideSheet.Expanded : SideSheet.Hidden);
        compare(sheet.progress, data.expanded ? 1 : 0);
    }

    // The modal sheet is Settling while it slides in and out, as the standard one
    function test_modalSettling() {
        const sheet = createTemporaryObject(modalComponent, testCase) as SideSheet;
        verify(sheet);
        sheet.open();
        wait(50);
        compare(sheet.sheetState, SideSheet.Settling, "sliding in");
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        tryVerify(() => testCase.isOpened(sheet));
        sheet.close();
        wait(50);
        compare(sheet.sheetState, SideSheet.Settling, "sliding out");
        tryCompare(sheet, "sheetState", SideSheet.Hidden);
    }

    // A room that changes its width while the sheet is open keeps the sheet at its edge
    function test_resizeWhileOpen() {
        const room = testCase.openRoom({}, false);
        room.width = 500;
        testCase.compareBox(testCase.box(room.sheet.background), [294, 100, 256, 400], 0.001, "sheet");
        room.height = 300;
        testCase.compareBox(testCase.box(room.sheet.background), [294, 100, 256, 300], 0.001, "sheet");
    }

    // opened() and closed() after drags: once for each stable state the sheet comes to
    function test_signalsAfterDrags() {
        const room = testCase.openRoom({}, false);
        const sheet = room.sheet;
        const spies = testCase.spiesOf(sheet);
        // slowly past the middle: hidden
        testCase.drag(500, 300, 160, 2, 100, false);
        tryCompare(sheet, "sheetState", SideSheet.Hidden);
        compare(spies.closed.count, 1);
        compare(spies.opened.count, 0);
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        compare(spies.opened.count, 1);
        // slowly, not past the middle: back to expanded, no signal
        testCase.drag(500, 300, 64, 2, 100, false);
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        compare(spies.opened.count, 1);
        compare(spies.closed.count, 1);
    }

    // The modal sheet keeps its content out of the window's safe area at the top, the bottom
    // and its edge, less its margin when detached; the surface goes to the edges
    function test_safeArea_data(): list<var> {
        return [
            {
                "tag": "docked",
                "detached": false,
                "box": [444, 0, 256, 800],
                "content": [444 + 24, 40, 256 - 48 - 30, 800 - 40 - 20]
            },
            {
                "tag": "detached",
                "detached": true,
                "box": [428, 16, 256, 768],
                "content": [428 + 24, 16 + 24, 256 - 48 - 14, 768 - 24 - 4]
            }
        ];
    }

    function test_safeArea(data: var) {
        const sheet = createTemporaryObject(modalComponent, testCase, {
            "detached": data.detached
        }) as SideSheet;
        verify(sheet);
        const overlay = sheet.T.Overlay.overlay;
        overlay.SafeArea.additionalMargins.top = 40;
        overlay.SafeArea.additionalMargins.right = 30;
        overlay.SafeArea.additionalMargins.bottom = 20;
        try {
            sheet.open();
            tryVerify(() => testCase.isSettledOpen(sheet));
            testCase.compareBox(testCase.box(sheet.background), data.box, 0.001, "surface");
            testCase.compareBox(testCase.box(sheet.contentItem), data.content, 0.001, "content");
        } finally {
            overlay.SafeArea.additionalMargins.top = 0;
            overlay.SafeArea.additionalMargins.right = 0;
            overlay.SafeArea.additionalMargins.bottom = 0;
        }
    }

    // A sheet destroyed in the turn of the event loop it was made in leaves no error behind
    function test_destroyedAtOnce() {
        failOnWarning(/TypeError|ReferenceError/);
        const sheet = modalComponent.createObject(testCase) as SideSheet;
        verify(sheet);
        sheet.destroy();
        wait(50);
    }

    // An action taken out of actions leaves the row
    // The theme of what a ThemedScene's sheet shows: that of its item, dark or light
    function compareSceneTheme(scene: ThemedScene, dark: bool, what: string) {
        compare(scene.inner.Theme.dark, dark, what + ": the item");
        compare(scene.filters.label.Theme.dark, dark, what + ": the content's theme");
        testCase.compareColor(scene.filters.label.color, scene.inner.Theme.colorScheme.onSurface, what + ": the content's label");
        compare(scene.apply.Theme.dark, dark, what + ": the action's theme");
        testCase.compareColor(scene.apply.Theme.colorScheme.primary, scene.inner.Theme.colorScheme.primary, what + ": the action's scheme");
    }

    // The modal sheet's popup follows the item it is declared in, as every popup of the style
    // (decision 0017): its content and its actions, made outside the popup, have the theme of
    // that item from the opening on, and follow a change of it while the sheet is open
    function test_modalContentFollowsTheItem() {
        const scene = createTemporaryObject(themedSceneComponent, testCase) as ThemedScene;
        verify(scene);
        const sheet = scene.sheet;
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        tryVerify(() => testCase.isOpened(sheet));
        testCase.compareSceneTheme(scene, true, "opened");
        scene.inner.Theme.brightness = Theme.Light;
        testCase.compareSceneTheme(scene, false, "made light");
        scene.inner.Theme.brightness = Theme.Dark;
        testCase.compareSceneTheme(scene, true, "made dark again");
    }

    function test_actionRemoved() {
        const room = testCase.createRoom({}, false);
        const sheet = room.sheet;
        const save = createTemporaryObject(actionComponent, testCase) as TextButton;
        const cancel = createTemporaryObject(actionComponent, testCase) as TextButton;
        sheet.actions = [save, cancel];
        sheet.open();
        tryCompare(sheet, "sheetState", SideSheet.Expanded);
        compare(cancel.parent, sheet.actionsItem);
        sheet.actions = [save];
        verify(cancel.parent !== sheet.actionsItem, "still in the row");
        verify(!cancel.visible, "still shown");
        compare(save.parent, sheet.actionsItem);
    }
}
