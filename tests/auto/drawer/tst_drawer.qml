// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// The Drawer against its source (drawer.dart; generated/drawer_defaults_m3.g.dart): its size,
// its side, its colors and corners, the scrim, how it opens and closes by the API, a tap on the
// scrim, Escape and drags, the platforms without a drag, the focus and what assistive
// technology is told. The moments of the motion are in tst_drawermotion.cpp and
// tst_draweranimation.cpp, on a clock of the test's own.
//
// The window is 500 x 600. Drags are given by a finger; their velocity counts from the times of
// the events: 16 px every 8 ms is fast, a rest of 60 ms before the lift has none.
TestCase {
    id: testCase

    name: "Drawer"
    when: windowShown
    visible: true
    width: 500
    height: 600

    component Below: MouseArea {
        id: below

        property alias drawer: drawer
        property alias button: button
        property int presses: 0

        width: 500
        height: 600
        onPressed: ++below.presses

        TextButton {
            id: button

            y: 540
            text: "button"
        }

        Drawer {
            id: drawer

            property alias inside: inside
            property alias slider: slider

            Theme.platform: Theme.Android
            Theme.brightness: Theme.Light

            TextButton {
                id: inside

                y: 60
                text: "inside"
            }

            Slider {
                id: slider

                y: 120
                width: 304
                value: 0.8
            }
        }
    }

    Component {
        id: belowComponent

        Below {}
    }

    SignalSpy {
        id: opened

        signalName: "opened"
    }

    SignalSpy {
        id: closed

        signalName: "closed"
    }

    function make(properties: var): Below {
        const below = createTemporaryObject(belowComponent, testCase) as Below;
        for (const name in properties)
            below.drawer[name] = properties[name];
        opened.target = below.drawer;
        closed.target = below.drawer;
        opened.clear();
        closed.clear();
        return below;
    }

    function openFully(drawer: Drawer): void {
        drawer.open();
        tryCompare(drawer, "opened", true);
        tryCompare(drawer, "position", 1);
    }

    function leftOf(drawer: Drawer): real {
        return drawer.background.mapToItem(testCase, 0, 0).x;
    }

    // A finger from there by so much, in steps of at most 16 px every 8 ms, that rests before it
    // lifts when it is told to
    function drag(x: real, y: real, byX: real, byY: real, rests: bool): void {
        const touch = touchEvent(testCase);
        touch.press(0, testCase, x, y).commit();
        const steps = Math.ceil(Math.max(Math.abs(byX), Math.abs(byY)) / 16);
        for (let i = 1; i <= steps; ++i) {
            wait(8);
            touch.move(0, testCase, x + byX * i / steps, y + byY * i / steps).commit();
        }
        if (rests) {
            wait(60);
            touch.move(0, testCase, x + byX, y + byY).commit();
        }
        touch.release(0, testCase, x + byX, y + byY).commit();
    }

    // The same with a mouse
    function dragMouse(x: real, y: real, byX: real, byY: real, rests: bool): void {
        mousePress(testCase, x, y);
        const steps = Math.ceil(Math.max(Math.abs(byX), Math.abs(byY)) / 16);
        for (let i = 1; i <= steps; ++i)
            mouseMove(testCase, x + byX * i / steps, y + byY * i / steps, 8);
        if (rests)
            mouseMove(testCase, x + byX, y + byY, 60);
        mouseRelease(testCase, x + byX, y + byY);
    }

    function swipe(x: real, by: real, rests: bool): void {
        drag(x, 300, by, 0, rests);
    }

    function cleanup(): void {
        const margins = testCase.Window.contentItem.SafeArea.additionalMargins;
        margins.left = 0;
        margins.right = 0;
    }

    function test_place_data(): var {
        return [
            {
                tag: "start",
                alignment: Drawer.Start,
                mirrored: false,
                right: false
            },
            {
                tag: "end",
                alignment: Drawer.End,
                mirrored: false,
                right: true
            },
            {
                tag: "start mirrored",
                alignment: Drawer.Start,
                mirrored: true,
                right: true
            },
            {
                tag: "end mirrored",
                alignment: Drawer.End,
                mirrored: true,
                right: false
            }
        ];
    }

    // drawer.dart:65, 302, 634-641, 695-703, 783-787; drawer_defaults_m3.g.dart:31-42
    function test_place(row: var): void {
        const below = make({
            alignment: row.alignment
        });
        below.LayoutMirroring.enabled = row.mirrored;
        below.LayoutMirroring.childrenInherit = true;
        const drawer = below.drawer;
        compare(drawer.edge, row.right ? Qt.RightEdge : Qt.LeftEdge);
        openFully(drawer);
        const surface = drawer.background as Rectangle;
        compare(leftOf(drawer), row.right ? 196 : 0);
        compare(surface.mapToItem(testCase, 0, 0).y, 0);
        compare(surface.width, 304);
        compare(surface.height, 600);
        compare(surface.topLeftRadius, row.right ? 16 : 0);
        compare(surface.bottomLeftRadius, row.right ? 16 : 0);
        compare(surface.topRightRadius, row.right ? 0 : 16);
        compare(surface.bottomRightRadius, row.right ? 0 : 16);
        compare(drawer.availableWidth, 304);
    }

    function test_edgeOfTheApp(): void {
        const below = make({
            edge: Qt.RightEdge
        });
        openFully(below.drawer);
        compare(leftOf(below.drawer), 196);
    }

    function test_width(): void {
        const below = make({
            width: 200
        });
        openFully(below.drawer);
        compare(below.drawer.background.width, 200);
        compare(leftOf(below.drawer), 0);
    }

    // drawer_defaults_m3.g.dart:11-26
    function test_colors_data(): var {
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

    function test_colors(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        drawer.Theme.brightness = row.brightness;
        const surface = drawer.background as Rectangle;
        const scheme = drawer.Theme.colorScheme;
        compare(surface.color, scheme.surfaceContainerLow);
        compare(drawer.elevation, 1);
        compare(drawer.barrierColor, Qt.rgba(scheme.scrim.r, scheme.scrim.g, scheme.scrim.b, 0.32));
        drawer.surfaceTintColor = "#ff0000";
        compare(surface.color, ElevationOverlay.applySurfaceTint(scheme.surfaceContainerLow, "#ff0000", 1));
        drawer.backgroundColor = "#00ff00";
        drawer.surfaceTintColor = "#00000000";
        compare(surface.color, "#00ff00");
    }

    function test_scrimFollowsThePosition(): void {
        const below = make({
            barrierColor: "#ff000000"
        });
        const drawer = below.drawer;
        drawer.dragMargin = 20;
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 5, 300).commit();
        touch.move(0, testCase, 30, 300).commit();
        // Qt gives the moves of a frame as one, and the way to the drag's start is not counted
        tryCompare(drawer, "visible", true);
        touch.move(0, testCase, 30 + 152, 300).commit();
        tryCompare(drawer, "position", 0.5);
        const color = grabImage(testCase).pixel(450, 20);
        fuzzyCompare(color.r, 0.5, 0.01);
        touch.move(0, testCase, 30, 300).commit();
        touch.release(0, testCase, 30, 300).commit();
        tryCompare(drawer, "visible", false);
    }

    function test_opensAndCloses(): void {
        const below = make({});
        const drawer = below.drawer;
        verify(!drawer.visible);
        drawer.open();
        verify(drawer.visible);
        verify(drawer.isDrawerOpen);
        compare(drawer.position, 0);
        tryCompare(opened, "count", 1);
        tryCompare(drawer, "position", 1);
        drawer.close();
        verify(!drawer.isDrawerOpen);
        verify(drawer.visible);
        tryCompare(closed, "count", 1);
        compare(drawer.position, 0);
        verify(!drawer.visible);
    }

    // Opened again on its way out: from where it is
    function test_opensAgainWhileItCloses(): void {
        const below = make({});
        const drawer = below.drawer;
        openFully(drawer);
        drawer.close();
        tryVerify(() => drawer.position < 0.9);
        // Qt's animations may go on by a tick within open() already
        const at = drawer.position;
        const places = [];
        const note = () => places.push(drawer.position);
        drawer.aboutToShow.connect(note);
        drawer.positionChanged.connect(note);
        drawer.open();
        compare(places[0], at);
        tryCompare(drawer, "position", 1);
        verify(places.length > 2);
        for (let i = 1; i < places.length; ++i)
            verify(places[i] >= places[i - 1]);
        tryCompare(drawer, "opened", true);
        compare(closed.count, 0);
    }

    function test_tapOnTheScrim_data(): var {
        return [
            {
                tag: "mouse, phone",
                platform: Theme.Android,
                finger: false,
                dismissible: true
            },
            {
                tag: "finger, phone",
                platform: Theme.Android,
                finger: true,
                dismissible: true
            },
            {
                tag: "mouse, desktop",
                platform: Theme.MacOS,
                finger: false,
                dismissible: true
            },
            {
                tag: "finger, desktop",
                platform: Theme.MacOS,
                finger: true,
                dismissible: true
            },
            {
                tag: "mouse, not dismissible",
                platform: Theme.Android,
                finger: false,
                dismissible: false
            },
            {
                tag: "finger, not dismissible",
                platform: Theme.Android,
                finger: true,
                dismissible: false
            }
        ];
    }

    // drawer.dart:775; scaffold.dart:3459-3476
    function test_tapOnTheScrim(row: var): void {
        const below = make({
            drawerBarrierDismissible: row.dismissible
        });
        const drawer = below.drawer;
        drawer.Theme.platform = row.platform;
        openFully(drawer);
        const tap = (x, y) => {
            if (row.finger) {
                const touch = touchEvent(testCase);
                touch.press(0, testCase, x, y).commit();
                touch.release(0, testCase, x, y).commit();
            } else {
                mouseClick(testCase, x, y);
            }
        };
        tap(150, 300);
        wait(50);
        compare(drawer.isDrawerOpen, true);
        tap(400, 300);
        compare(drawer.isDrawerOpen, !row.dismissible);
        if (row.dismissible) {
            tryCompare(drawer, "visible", false);
        } else {
            wait(50);
            compare(drawer.position, 1);
        }
        compare(below.presses, 0);
    }

    function test_escape_data(): var {
        return [
            {
                tag: "escape",
                key: Qt.Key_Escape,
                dismissible: true
            },
            {
                tag: "not dismissible",
                key: Qt.Key_Escape,
                dismissible: false
            }
        ];
    }

    function test_escape(row: var): void {
        const below = make({
            drawerBarrierDismissible: row.dismissible
        });
        openFully(below.drawer);
        keyClick(row.key);
        compare(below.drawer.isDrawerOpen, !row.dismissible);
        if (row.dismissible)
            tryCompare(below.drawer, "visible", false);
    }

    function test_dragFromTheEdge_data(): var {
        return [
            {
                tag: "flung open",
                alignment: Drawer.Start,
                from: 5,
                by: 100,
                rests: false,
                opens: true
            },
            {
                tag: "beyond the half",
                alignment: Drawer.Start,
                from: 5,
                by: 200,
                rests: true,
                opens: true
            },
            {
                tag: "below the half",
                alignment: Drawer.Start,
                from: 5,
                by: 120,
                rests: true,
                opens: false
            },
            {
                tag: "at the end",
                alignment: Drawer.End,
                from: 495,
                by: -100,
                rests: false,
                opens: true
            },
            {
                tag: "beside the strip",
                alignment: Drawer.Start,
                from: 40,
                by: 100,
                rests: false,
                opens: false
            }
        ];
    }

    // drawer.dart:66-67, 653-675, 721-737
    function test_dragFromTheEdge(row: var): void {
        const below = make({
            alignment: row.alignment
        });
        const drawer = below.drawer;
        swipe(row.from, row.by, row.rests);
        compare(drawer.isDrawerOpen, row.opens);
        if (row.opens) {
            tryCompare(drawer, "position", 1);
            verify(drawer.opened);
        } else {
            tryCompare(drawer, "visible", false);
            compare(drawer.position, 0);
        }
    }

    function test_noDragFromTheEdge_data(): var {
        return [
            {
                tag: "macOS",
                platform: Theme.MacOS
            },
            {
                tag: "linux",
                platform: Theme.Linux
            },
            {
                tag: "windows",
                platform: Theme.Windows
            },
            {
                tag: "no open gesture",
                enableOpenDragGesture: false
            },
            {
                tag: "not interactive",
                interactive: false
            },
            {
                tag: "no strip",
                dragMargin: 0
            }
        ];
    }

    // drawer.dart:706-709, 721-740
    function test_noDragFromTheEdge(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        if (row.platform !== undefined)
            drawer.Theme.platform = row.platform;
        for (const name of ["enableOpenDragGesture", "interactive", "dragMargin"]) {
            if (row[name] !== undefined)
                drawer[name] = row[name];
        }
        swipe(5, 200, false);
        verify(!drawer.visible);
    }

    // The strip lets presses through (HitTestBehavior.translucent, drawer.dart:729)
    function test_pressInTheStripReachesThePage(): void {
        const below = make({});
        mouseClick(testCase, 5, 300);
        compare(below.presses, 1);
        verify(!below.drawer.visible);
    }

    function test_dragTheOpenDrawer_data(): var {
        return [
            {
                tag: "flung closed",
                platform: Theme.Android,
                from: 250,
                by: -100,
                rests: false,
                opens: false
            },
            {
                tag: "let go beyond the half",
                platform: Theme.Android,
                from: 250,
                by: -100,
                rests: true,
                opens: true
            },
            {
                tag: "let go below the half",
                platform: Theme.Android,
                from: 250,
                by: -200,
                rests: true,
                opens: false
            },
            {
                tag: "from the scrim",
                platform: Theme.Android,
                from: 450,
                by: -100,
                rests: false,
                opens: false
            },
            {
                tag: "on the scrim to open",
                platform: Theme.Android,
                from: 350,
                by: 100,
                rests: true,
                opens: true
            },
            {
                tag: "desktop",
                platform: Theme.MacOS,
                from: 250,
                by: -100,
                rests: false,
                opens: true
            }
        ];
    }

    // drawer.dart:802-811
    function test_dragTheOpenDrawer(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        drawer.Theme.platform = row.platform;
        openFully(drawer);
        swipe(row.from, row.by, row.rests);
        compare(drawer.isDrawerOpen, row.opens);
        if (row.opens)
            tryCompare(drawer, "position", 1);
        else
            tryCompare(drawer, "visible", false);
    }

    // drawer.dart:608-622: a drawer on its way out is caught by a press, and goes to its nearer
    // end when that was no drag
    function test_caughtWhileItCloses(): void {
        const below = make({});
        const drawer = below.drawer;
        openFully(drawer);
        drawer.close();
        tryVerify(() => drawer.position < 0.95);
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 50, 300).commit();
        const at = drawer.position;
        verify(at > 0.5);
        wait(100);
        compare(drawer.position, at);
        verify(drawer.visible);
        touch.release(0, testCase, 50, 300).commit();
        verify(drawer.isDrawerOpen);
        tryCompare(drawer, "position", 1);
        compare(closed.count, 0);
    }

    function test_buttonInTheDrawer(): void {
        const below = make({});
        const drawer = below.drawer;
        openFully(drawer);
        let clicks = 0;
        drawer.inside.clicked.connect(() => ++clicks);
        mouseClick(drawer.inside);
        compare(clicks, 1);
        const touch = touchEvent(testCase);
        const at = drawer.inside.mapToItem(testCase, 20, 20);
        touch.press(0, testCase, at.x, at.y).commit();
        touch.release(0, testCase, at.x, at.y).commit();
        compare(clicks, 2);
        verify(drawer.isDrawerOpen);
    }

    function test_focus(): void {
        const below = make({});
        const drawer = below.drawer;
        // Popups that other tests destroyed while they were open leave the window's overlay the
        // item to give the focus back to, until the next one closes (Qt 6.11.3: qquickpopup.cpp,
        // prepareEnterTransition(), finalizeExitTransition())
        openFully(drawer);
        drawer.close();
        tryCompare(drawer, "visible", false);
        below.button.forceActiveFocus();
        verify(below.button.activeFocus);
        openFully(drawer);
        verify(!below.button.activeFocus);
        verify(drawer.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(drawer.inside.activeFocus);
        keyClick(Qt.Key_Tab);
        verify(!below.button.activeFocus);
        drawer.close();
        tryCompare(drawer, "visible", false);
        verify(below.button.activeFocus);
    }

    // drawer.dart:273-282, 299
    function test_accessible_data(): var {
        return [
            {
                tag: "android",
                platform: Theme.Android,
                name: "Navigation menu"
            },
            {
                tag: "windows",
                platform: Theme.Windows,
                name: "Navigation menu"
            },
            {
                tag: "ios",
                platform: Theme.IOS,
                name: ""
            },
            {
                tag: "macOS",
                platform: Theme.MacOS,
                name: ""
            }
        ];
    }

    function test_accessible(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        drawer.Theme.platform = row.platform;
        const item = drawer.contentItem.parent;
        compare(item.Accessible.role, Accessible.Dialog);
        compare(item.Accessible.name, row.name);
        drawer.semanticLabel = "Menu";
        compare(item.Accessible.name, "Menu");
    }

    function test_shadow(): void {
        const below = make({
            elevation: 12,
            shadowColor: "#000000",
            barrierColor: "#00000000"
        });
        openFully(below.drawer);
        const surface = below.drawer.background;
        let shadow = null;
        for (const child of surface.children) {
            if (child as ElevationShadow)
                shadow = child;
        }
        verify(shadow !== null);
        verify(shadow.visible);
        compare(shadow.elevation, 12);
        compare(shadow.topRightRadius, 16);
        compare(shadow.topLeftRadius, 0);
        below.drawer.shadowColor = "#00000000";
        verify(!shadow.visible);
    }

    // drawer.dart:654-656: a drawer that a drag took all the way in is gone when the finger lifts
    function test_shutByADrag(): void {
        const below = make({});
        openFully(below.drawer);
        swipe(450, -430, true);
        compare(below.drawer.position, 0);
        wait(80);
        verify(!below.drawer.visible);
        compare(closed.count, 1);
        mouseClick(testCase, 450, 500);
        compare(below.presses, 1);
    }

    // drawer.dart:541-606: back takes the drawer's history entry away, whatever
    // drawerBarrierDismissible says, which is about the scrim and Escape
    function test_backButton(): void {
        const below = make({
            drawerBarrierDismissible: false
        });
        const drawer = below.drawer;
        openFully(drawer);
        keyClick(Qt.Key_Escape);
        verify(drawer.isDrawerOpen);
        keyClick(Qt.Key_Back);
        verify(!drawer.isDrawerOpen);
        tryCompare(drawer, "visible", false);
    }

    // drawer.dart:680-683, 613-616: open() goes on under the finger, and lifting it changes nothing
    function test_openWhileAPressHoldsIt(): void {
        const below = make({});
        const drawer = below.drawer;
        drawer.open();
        // on its surface: a press on the scrim that lifts where it began is a tap, which closes the
        // drawer (drawer.dart:774-775)
        tryVerify(() => drawer.position > 0.1);
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 5, 300).commit();
        wait(30);
        const at = drawer.position;
        verify(at < 1);
        wait(50);
        compare(drawer.position, at);
        drawer.open();
        verify(drawer.isDrawerOpen);
        tryCompare(drawer, "position", 1);
        touch.release(0, testCase, 5, 300).commit();
        wait(50);
        verify(drawer.isDrawerOpen);
        compare(drawer.position, 1);
        compare(closed.count, 0);
    }

    function test_pressOnTheScrimThatMoves_data(): var {
        return [
            {
                tag: "finger, up and down, phone",
                platform: Theme.Android,
                finger: true,
                by: 200,
                closes: false
            },
            {
                tag: "mouse, up and down, desktop",
                platform: Theme.MacOS,
                finger: false,
                by: 200,
                closes: false
            },
            {
                tag: "finger, a little, phone",
                platform: Theme.Android,
                finger: true,
                by: 12,
                closes: true
            },
            {
                tag: "mouse, a little, desktop",
                platform: Theme.MacOS,
                finger: false,
                by: 12,
                closes: true
            }
        ];
    }

    // drawer.dart:774-775; flutter: gestures/recognizer.dart:724-736: a tap ends beyond 18 px
    function test_pressOnTheScrimThatMoves(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        drawer.Theme.platform = row.platform;
        openFully(drawer);
        if (row.finger)
            drag(420, 200, 0, row.by, true);
        else
            dragMouse(420, 200, 0, row.by, true);
        compare(drawer.isDrawerOpen, !row.closes);
        if (row.closes)
            return;
        // the next tap is one again
        mouseClick(testCase, 420, 200);
        verify(!drawer.isDrawerOpen);
    }

    function test_dragFromAButton_data(): var {
        return [
            {
                tag: "finger",
                finger: true
            },
            {
                tag: "mouse",
                finger: false
            }
        ];
    }

    // drawer.dart:802-811: the drag takes the press from what it began on
    function test_dragFromAButton(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        openFully(drawer);
        let clicks = 0;
        drawer.inside.clicked.connect(() => ++clicks);
        const at = drawer.inside.mapToItem(testCase, drawer.inside.width - 10, drawer.inside.height / 2);
        if (row.finger)
            drag(at.x, at.y, -at.x, 0, false);
        else
            dragMouse(at.x, at.y, -at.x, 0, false);
        verify(!drawer.isDrawerOpen);
        compare(clicks, 0);
        tryCompare(drawer, "visible", false);
    }

    function test_sliderKeepsItsDrag_data(): var {
        return [
            {
                tag: "finger",
                step: 0
            },
            {
                tag: "mouse, slow",
                step: 2
            },
            {
                tag: "mouse, fast",
                step: 12
            }
        ];
    }

    // The inner recognizer wins (flutter: gestures/monodrag.dart, the source's slider.dart:1156)
    function test_sliderKeepsItsDrag(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        openFully(drawer);
        const slider = drawer.slider;
        const at = slider.mapToItem(testCase, slider.width * 0.78, slider.height / 2);
        let lowest = 1;
        drawer.positionChanged.connect(() => lowest = Math.min(lowest, drawer.position));
        if (row.step === 0) {
            drag(at.x, at.y, -120, 0, true);
        } else {
            mousePress(testCase, at.x, at.y);
            for (let x = row.step; x <= 120; x += row.step)
                mouseMove(testCase, at.x - x, at.y, 4);
            mouseRelease(testCase, at.x - 120, at.y);
        }
        compare(lowest, 1);
        verify(slider.value < 0.6);
        verify(drawer.isDrawerOpen);
        // beside it the drawer has the drags
        drag(at.x, 300, -150, 0, false);
        verify(!drawer.isDrawerOpen);
    }

    // drawer.dart:798-811
    function test_mouseDrag(): void {
        const below = make({});
        const drawer = below.drawer;
        dragMouse(5, 300, 200, 0, true);
        verify(drawer.isDrawerOpen);
        tryCompare(drawer, "position", 1);
        compare(below.presses, 1);
        dragMouse(250, 300, -200, 0, true);
        verify(!drawer.isDrawerOpen);
        tryCompare(drawer, "visible", false);
    }

    // _directionFactor (drawer.dart:634-641)
    function test_dragMirrored(): void {
        const below = make({});
        const drawer = below.drawer;
        below.LayoutMirroring.enabled = true;
        below.LayoutMirroring.childrenInherit = true;
        swipe(5, 100, false);
        verify(!drawer.visible);
        swipe(495, -100, false);
        verify(drawer.isDrawerOpen);
        tryCompare(drawer, "position", 1);
        compare(leftOf(drawer), 196);
        swipe(300, 100, false);
        verify(!drawer.isDrawerOpen);
        tryCompare(drawer, "visible", false);
    }

    // drawer.dart:711-719
    function test_stripWithTheInsets(): void {
        const below = make({});
        const drawer = below.drawer;
        const margins = testCase.Window.contentItem.SafeArea.additionalMargins;
        margins.left = 40;
        margins.right = 10;
        compare(drawer.dragMargin, 60);
        drawer.alignment = Drawer.End;
        compare(drawer.dragMargin, 30);
        drawer.alignment = Drawer.Start;
        swipe(50, 100, false);
        verify(drawer.isDrawerOpen);
        tryCompare(drawer, "position", 1);
        // the surface goes under them
        compare(leftOf(drawer), 0);
    }

    // drawer.dart:302: a width in the constraints of the window
    function test_widerThanTheWindow(): void {
        const below = make({
            width: 700
        });
        const drawer = below.drawer;
        openFully(drawer);
        const window = testCase.Window.window;
        compare(drawer.width, window.width);
        compare(drawer.background.width, window.width);
        compare(leftOf(drawer), 0);
        drawer.width = 200;
        compare(drawer.background.width, 200);
        compare(leftOf(drawer), 0);
        drawer.width = 800;
        compare(drawer.background.width, window.width);
    }

    function test_windowResized(): void {
        const below = make({
            alignment: Drawer.End
        });
        const drawer = below.drawer;
        drawer.width = 550;
        openFully(drawer);
        const window = testCase.Window.window;
        const width = window.width;
        const height = window.height;
        compare(drawer.background.width, width);
        window.width = width + 100;
        window.height = height + 50;
        tryCompare(drawer.background, "height", height + 50);
        tryCompare(drawer.background, "width", 550);
        const right = drawer.background.mapToItem(null, 550, 0).x;
        window.width = width;
        window.height = height;
        tryCompare(drawer.background, "width", width);
        compare(right, width + 100);
        verify(drawer.isDrawerOpen);
    }

    function test_destroyedWhileOpen(): void {
        const page = make({});
        const above = belowComponent.createObject(testCase) as Below;
        openFully(above.drawer);
        above.destroy();
        wait(50);
        mouseClick(testCase, 450, 300);
        compare(page.presses, 1);
        openFully(page.drawer);
    }

    component Bound: Item {
        id: page

        property alias drawer: boundDrawer
        property bool menuOpen: false
        property real wanted: 300

        width: 500
        height: 600

        Drawer {
            id: boundDrawer

            Theme.platform: Theme.Android
            visible: page.menuOpen
            width: page.wanted
        }
    }

    Component {
        id: boundComponent

        Bound {}
    }

    function test_boundVisible_data(): var {
        return [
            {
                tag: "open()",
                show: drawer => drawer.open()
            },
            {
                tag: "drag from the edge",
                show: () => swipe(5, 150, false)
            }
        ];
    }

    // A binding of visible stays, as with Qt's own open() and close()
    function test_boundVisible(row: var): void {
        const page = createTemporaryObject(boundComponent, testCase) as Bound;
        const drawer = page.drawer;
        row.show(drawer);
        verify(drawer.visible);
        tryCompare(drawer, "position", 1);
        page.menuOpen = true;
        verify(drawer.isDrawerOpen);
        page.menuOpen = false;
        verify(!drawer.isDrawerOpen);
        tryCompare(drawer, "visible", false);
        page.menuOpen = true;
        verify(drawer.visible);
        tryCompare(drawer, "position", 1);
        // closed by the drawer itself, and opened again by the app
        drawer.close();
        tryCompare(drawer, "visible", false);
        page.menuOpen = false;
        page.menuOpen = true;
        verify(drawer.visible);
        tryCompare(drawer, "position", 1);
    }

    // A binding of width stays too, also while the window is narrower
    function test_boundWidth(): void {
        const page = createTemporaryObject(boundComponent, testCase) as Bound;
        const drawer = page.drawer;
        page.wanted = 700;
        openFully(drawer);
        const window = testCase.Window.window;
        const width = window.width;
        compare(drawer.width, width);
        page.wanted = 200;
        compare(drawer.width, 200);
        page.wanted = 800;
        compare(drawer.width, width);
        window.width = width + 100;
        tryCompare(drawer, "width", width + 100);
        page.wanted = width + 50;
        compare(drawer.width, width + 50);
        window.width = width;
        tryCompare(drawer, "width", width);
        page.wanted = 250;
        compare(drawer.width, 250);
        compare(leftOf(drawer), 0);
    }

    function test_slantingDrag_data(): var {
        return [
            {
                tag: "finger",
                finger: true
            },
            {
                tag: "mouse",
                finger: false
            }
        ];
    }

    // Only the way sideways counts (flutter: gestures/monodrag.dart:1033)
    function test_slantingDrag(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        const go = row.finger ? drag : dragMouse;
        go(5, 100, 210, 280, true);
        verify(drawer.isDrawerOpen);
        tryCompare(drawer, "position", 1);
        go(250, 200, -210, 280, true);
        verify(!drawer.isDrawerOpen);
        tryCompare(drawer, "visible", false);
    }

    component Scrolling: Item {
        id: scrolling

        property alias drawer: scrollingDrawer
        property alias list: list

        width: 500
        height: 600

        Flickable {
            id: list

            anchors.fill: parent
            contentHeight: 2000
            flickableDirection: Flickable.VerticalFlick
            boundsBehavior: Flickable.StopAtBounds
        }

        Drawer {
            id: scrollingDrawer

            Theme.platform: Theme.Android
        }
    }

    Component {
        id: scrollingComponent

        Scrolling {}
    }

    function test_edgeOverAListAtItsEnd_data(): var {
        return [
            {
                tag: "list at the top, down",
                contentHeight: 2000,
                byX: 80,
                byY: 300,
                opens: false
            },
            {
                tag: "short list, down",
                contentHeight: 200,
                byX: 80,
                byY: 300,
                opens: false
            },
            {
                tag: "sideways, list at the top",
                contentHeight: 2000,
                byX: 210,
                byY: 60,
                opens: true
            },
            {
                tag: "sideways, short list",
                contentHeight: 200,
                byX: 210,
                byY: 60,
                opens: true
            }
        ];
    }

    // The page's list has a drag that goes up or down first, also where it cannot go that way
    // (flutter: widgets/scroll_view.dart:140-147)
    function test_edgeOverAListAtItsEnd(row: var): void {
        const page = createTemporaryObject(scrollingComponent, testCase) as Scrolling;
        const drawer = page.drawer;
        page.list.contentHeight = row.contentHeight;
        waitForRendering(testCase);
        let furthest = 0;
        drawer.positionChanged.connect(() => furthest = Math.max(furthest, drawer.position));
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 5, 100).commit();
        for (let i = 1; i <= 40; ++i) {
            wait(8);
            touch.move(0, testCase, 5 + row.byX * i / 40, 100 + row.byY * i / 40).commit();
        }
        wait(60);
        touch.release(0, testCase, 5 + row.byX, 100 + row.byY).commit();
        compare(page.list.contentY, 0);
        if (row.opens) {
            verify(furthest > 0.5);
            verify(drawer.isDrawerOpen);
            tryCompare(drawer, "position", 1);
        } else {
            compare(furthest, 0);
            verify(!drawer.visible);
        }
    }

    // Not the source's, which goes on until the last finger is lifted (flutter:
    // widgets/scroll_configuration.dart:127-139): the drag ends with a second one, and
    // the drawer goes to its nearer end (DrawerDrag.qml)
    function test_secondFinger(): void {
        const below = make({});
        const drawer = below.drawer;
        const touch = touchEvent(testCase);
        touch.press(0, testCase, 5, 300).commit();
        for (let x = 20; x <= 230; x += 15) {
            wait(8);
            touch.move(0, testCase, x, 300).commit();
        }
        wait(60);
        verify(drawer.position > 0.5);
        verify(drawer.position < 1);
        touch.stationary(0).press(1, testCase, 100, 450).commit();
        tryCompare(drawer, "position", 1);
        verify(drawer.isDrawerOpen);
        touch.release(0, testCase, 230, 300).release(1, testCase, 100, 450).commit();
        wait(50);
        verify(drawer.visible);
    }

    function test_mouseAcrossTheScrim_data(): var {
        return [
            {
                tag: "phone, 2",
                platform: Theme.Android,
                by: -2,
                closes: false
            },
            {
                tag: "phone, 10",
                platform: Theme.Android,
                by: -10,
                closes: false
            },
            {
                tag: "phone, 18",
                platform: Theme.IOS,
                by: -18,
                closes: false
            },
            {
                tag: "desktop, 10",
                platform: Theme.MacOS,
                by: -10,
                closes: true
            }
        ];
    }

    // Where the drawer can be dragged, its drag has a mouse after 1 px sideways (flutter:
    // gestures/events.dart:2552-2555, gestures/constants.dart:103), which ends the tap on the scrim
    // (drawer.dart:774-775), and the drawer goes back to its nearer end (drawer.dart:671-674);
    // elsewhere there is the tap alone
    function test_mouseAcrossTheScrim(row: var): void {
        const below = make({});
        const drawer = below.drawer;
        drawer.Theme.platform = row.platform;
        openFully(drawer);
        mousePress(testCase, 420, 300);
        for (let x = -2; x >= row.by; x -= 2)
            mouseMove(testCase, 420 + x, 300, 8);
        wait(60);
        mouseRelease(testCase, 420 + row.by, 300);
        compare(drawer.isDrawerOpen, !row.closes);
        if (!row.closes)
            tryCompare(drawer, "position", 1);
        else
            tryCompare(drawer, "visible", false);
    }

    function test_destroyedWhileItMoves_data(): var {
        return [
            {
                tag: "opening",
                closing: false
            },
            {
                tag: "closing",
                closing: true
            }
        ];
    }

    function test_destroyedWhileItMoves(row: var): void {
        const page = make({});
        const above = belowComponent.createObject(testCase) as Below;
        if (row.closing) {
            openFully(above.drawer);
            above.drawer.close();
            tryVerify(() => above.drawer.position < 0.9);
        } else {
            above.drawer.open();
            tryVerify(() => above.drawer.position > 0.1);
        }
        verify(above.drawer.position > 0 && above.drawer.position < 1);
        above.destroy();
        wait(50);
        mouseClick(testCase, 450, 300);
        compare(page.presses, 1);
        openFully(page.drawer);
    }
}
