// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3

// LinearProgressIndicator and CircularProgressIndicator as QML uses them: the defaults of
// the source, the boxes of their parts against the reference's measures, the value through
// from and to. What they show at a moment of the indeterminate animation, and that it
// rests, is tested in tst_progressanimation.cpp, on a clock of the test.
TestCase {
    id: testCase

    // The reference scenes linear_progress/*: a box of 240 by 48 with a bar of 200 wide in
    // its middle (tools/golden/lib/scenes/progress.dart)
    component LinearScene: Item {
        property alias bar: barItem

        width: 240
        height: 48
        Theme.brightness: Theme.Light

        LinearProgressIndicator {
            id: barItem

            anchors.centerIn: parent
            anchors.alignWhenCentered: false
            width: 200
        }
    }

    // The reference scenes circular_progress/*: a box of 96 by 96 with the indicator in its
    // middle
    component CircularScene: Item {
        property alias ring: ringItem

        width: 96
        height: 96
        Theme.brightness: Theme.Light

        CircularProgressIndicator {
            id: ringItem

            anchors.centerIn: parent
            anchors.alignWhenCentered: false
        }
    }

    function createLinear(): LinearScene {
        return createTemporaryObject(linearComponent, testCase.parent) as LinearScene;
    }

    function createCircular(): CircularScene {
        return createTemporaryObject(circularComponent, testCase.parent) as CircularScene;
    }

    function rectOf(scene: Item, part: Item): rect {
        return part.mapToItem(scene, Qt.rect(0, 0, part.width, part.height));
    }

    function test_linearDefaults() {
        const scene = createLinear();
        const bar = scene.bar;
        compare(bar.minHeight, 4); // progress_indicator.dart:1600
        compare(bar.implicitHeight, 4);
        compare(bar.height, 4);
        compare(bar.implicitWidth, 0);
        compare(bar.borderRadius, 0);
        compare(bar.color, scene.Theme.colorScheme.primary); // progress_indicator.dart:1594
        // progress_indicator.dart:1597
        compare(bar.backgroundColor, scene.Theme.colorScheme.secondaryContainer);
        // Qt's ProgressBar
        compare(bar.value, 0);
        compare(bar.from, 0);
        compare(bar.to, 1);
        verify(!bar.indeterminate);
        // the track, and no line at 0 (progress_indicator.dart:284)
        verify(bar.background);
        compare(bar.indicatorItem, null);
        compare(bar.indicator2Item, null);
    }

    function test_linearColorsFollowTheTheme() {
        const scene = createLinear();
        const bar = scene.bar;
        bar.value = 0.5;
        // the baseline scheme's primary and secondaryContainer, light and dark
        compare(bar.color, "#6750a4");
        compare(bar.backgroundColor, "#e8def8");
        scene.Theme.brightness = Theme.Dark;
        compare(bar.color, "#d0bcff");
        compare(bar.backgroundColor, "#4a4458");
        compare((bar.indicatorItem as Rectangle).color, "#d0bcff");
        compare((bar.background.children[0] as Rectangle).color, "#4a4458");
        bar.color = "#ff0000";
        bar.backgroundColor = "#00ff00";
        compare((bar.indicatorItem as Rectangle).color, "#ff0000");
        compare((bar.background.children[0] as Rectangle).color, "#00ff00");
    }

    function test_linearDeterminateAgainstReference_data() {
        // the parts track and indicator of
        // tools/golden/reference/linear_progress/determinate_<n>.enabled.macos.light.json
        return [
            {
                tag: "25",
                value: 0.25,
                indicator: Qt.rect(20, 22, 50, 4)
            },
            {
                tag: "50",
                value: 0.5,
                indicator: Qt.rect(20, 22, 100, 4)
            },
            {
                tag: "100",
                value: 1,
                indicator: Qt.rect(20, 22, 200, 4)
            }
        ];
    }

    function test_linearDeterminateAgainstReference(data) {
        const scene = createLinear();
        scene.bar.value = data.value;
        compare(rectOf(scene, scene.bar.background), Qt.rect(20, 22, 200, 4));
        verify(scene.bar.indicatorItem);
        compare(rectOf(scene, scene.bar.indicatorItem), data.indicator);
        compare(scene.bar.indicator2Item, null);
    }

    function test_linearDrawsTrackAndLine() {
        // a scene of 120 by 48 with the bar at (20, 22), 80 by 4
        const scene = createLinear();
        scene.width = 120;
        scene.bar.width = 80;
        scene.bar.value = 0.5;
        waitForRendering(scene);
        const ratio = scene.Screen.devicePixelRatio;
        const image = grabImage(scene);
        const colorAt = (x, y) => image.pixel(Math.floor(x * ratio), Math.floor(y * ratio));
        // the line from the start to the middle, the track from there
        compare(colorAt(21, 24), "#6750a4");
        compare(colorAt(59, 24), "#6750a4");
        compare(colorAt(61, 24), "#e8def8");
        compare(colorAt(99, 24), "#e8def8");
        // square ends, and nothing beside the bar
        compare(colorAt(20.2, 22.2), "#6750a4");
        compare(colorAt(99.8, 25.8), "#e8def8");
        compare(colorAt(19, 24), "#ffffff");
        compare(colorAt(101, 24), "#ffffff");
        compare(colorAt(60, 21), "#ffffff");
        compare(colorAt(60, 27), "#ffffff");
    }

    // The source's value is Qt's position: the value between from and to, kept inside
    // (progress_indicator.dart:265)
    function test_linearValueThroughFromAndTo() {
        const scene = createLinear();
        const bar = scene.bar;
        bar.from = 10;
        bar.to = 50;
        bar.value = 20;
        compare(bar.indicatorItem.width, 50);
        bar.value = 70;
        compare(bar.value, 50);
        compare(bar.indicatorItem.width, 200);
        bar.value = -5;
        compare(bar.value, 10);
        compare(bar.indicatorItem, null);
        bar.value = 30;
        compare(bar.indicatorItem.x, 0);
        compare(bar.indicatorItem.width, 100);
    }

    // From right to left the bar starts at the right (progress_indicator.dart:225-227)
    function test_linearFollowsTheLayoutDirection() {
        const scene = createLinear();
        scene.bar.value = 0.25;
        scene.LayoutMirroring.enabled = true;
        scene.LayoutMirroring.childrenInherit = true;
        compare(rectOf(scene, scene.bar.indicatorItem), Qt.rect(170, 22, 50, 4));
        compare(rectOf(scene, scene.bar.background), Qt.rect(20, 22, 200, 4));
    }

    function test_linearHeightAndRadius() {
        const scene = createLinear();
        const bar = scene.bar;
        bar.value = 0.5;
        bar.minHeight = 8;
        compare(bar.height, 8);
        compare(bar.indicatorItem.height, 8);
        // a height of its own: the bar fills it
        bar.height = 12;
        compare(bar.indicatorItem.height, 12);
        compare(bar.background.height, 12);

        bar.borderRadius = 6;
        compare((bar.indicatorItem as Rectangle).radius, 6);
        compare((bar.background.children[0] as Rectangle).radius, 6);
        scene.width = 120;
        bar.width = 80;
        waitForRendering(scene);
        const ratio = scene.Screen.devicePixelRatio;
        const image = grabImage(scene);
        const colorAt = (x, y) => image.pixel(Math.floor(x * ratio), Math.floor(y * ratio));
        // the bar is at (20, 18), 80 by 12: round ends of the line and of the track
        compare(colorAt(20.3, 18.3), "#ffffff");
        compare(colorAt(99.7, 29.7), "#ffffff");
        compare(colorAt(22, 24), "#6750a4");
        compare(colorAt(98, 24), "#e8def8");
        // the line's round end lies on the track, which goes through below it
        compare(colorAt(59.7, 18.3), "#e8def8");
    }

    function test_linearIndeterminateHasNoValueLine() {
        const scene = createLinear();
        const bar = scene.bar;
        bar.value = 0.5;
        verify(bar.indicatorItem);
        // at its start the indeterminate indicator is the track alone; the value's line is
        // gone at once
        bar.indeterminate = true;
        bar.visible = false; // so that no time passes for it
        compare(bar.indicatorItem, null);
        compare(bar.indicator2Item, null);
        bar.indeterminate = false;
        compare(bar.indicatorItem.width, 100);
    }

    function test_linearIndeterminateMoves() {
        const scene = createLinear();
        scene.bar.indeterminate = true;
        // the first line appears, later the second one; the times are in
        // tst_progressanimation.cpp
        tryVerify(() => scene.bar.indicatorItem !== null);
        compare(scene.bar.indicator2Item, null);
        tryVerify(() => scene.bar.indicator2Item !== null, 3000);
    }

    function test_circularDefaults() {
        const scene = createCircular();
        const ring = scene.ring;
        // progress_indicator.dart:1584
        compare(ring.implicitWidth, 36);
        compare(ring.implicitHeight, 36);
        compare(ring.width, 36);
        compare(ring.height, 36);
        compare(ring.strokeWidth, 4); // progress_indicator.dart:1578
        compare(ring.strokeAlign, 0); // progress_indicator.dart:1581
        // butt with a value, square without (progress_indicator.dart:768-775)
        compare(ring.strokeCap, CircularProgressIndicator.Butt);
        ring.indeterminate = true;
        compare(ring.strokeCap, CircularProgressIndicator.Square);
        ring.indeterminate = false;
        compare(ring.color, scene.Theme.colorScheme.primary); // progress_indicator.dart:1575
        // no track
        compare(ring.backgroundColor, Qt.rgba(0, 0, 0, 0));
        compare(ring.value, 0);
        compare(ring.from, 0);
        compare(ring.to, 1);
        verify(!ring.indeterminate);
    }

    function test_circularColorsFollowTheTheme() {
        const scene = createCircular();
        compare(scene.ring.color, "#6750a4");
        scene.Theme.brightness = Theme.Dark;
        compare(scene.ring.color, "#d0bcff");
        compare(scene.ring.backgroundColor, Qt.rgba(0, 0, 0, 0));
    }

    function test_circularAgainstReference_data() {
        // the part indicator of
        // tools/golden/reference/circular_progress/determinate_<n>.enabled.macos.light.json
        // and indeterminate.indeterminate-<ms>.macos.light.json: the same box in all of them
        return [
            {
                tag: "25",
                value: 0.25,
                indeterminate: false
            },
            {
                tag: "50",
                value: 0.5,
                indeterminate: false
            },
            {
                tag: "100",
                value: 1,
                indeterminate: false
            },
            {
                tag: "indeterminate",
                value: 0,
                indeterminate: true
            }
        ];
    }

    function test_circularAgainstReference(data) {
        const scene = createCircular();
        scene.ring.value = data.value;
        scene.ring.indeterminate = data.indeterminate;
        verify(scene.ring.indicatorItem);
        compare(rectOf(scene, scene.ring.indicatorItem), Qt.rect(28, 28, 40, 40));
        // the indicator itself is the 36 inside of that
        compare(rectOf(scene, scene.ring), Qt.rect(30, 30, 36, 36));
    }

    // strokeWidth / 2 * -strokeAlign moves the arc's box in (progress_indicator.dart:733-735)
    function test_circularStrokeAlign() {
        const scene = createCircular();
        const ring = scene.ring;
        // inside: the stroke ends at the indicator's edge
        ring.strokeAlign = -1;
        compare(rectOf(scene, ring.indicatorItem), Qt.rect(30, 30, 36, 36));
        // outside: it begins there
        ring.strokeAlign = 1;
        compare(rectOf(scene, ring.indicatorItem), Qt.rect(26, 26, 44, 44));
        ring.strokeAlign = 0;
        ring.strokeWidth = 8;
        compare(rectOf(scene, ring.indicatorItem), Qt.rect(26, 26, 44, 44));
        // a size of its own
        ring.strokeWidth = 4;
        ring.width = 60;
        ring.height = 48;
        compare(ring.indicatorItem.width, 64);
        compare(ring.indicatorItem.height, 52);
    }

    // A point on the middle of the stroke, at an angle in degrees clockwise from twelve
    // o'clock, in the scene of 96 by 96
    function onRing(angle: real): point {
        const radians = (angle - 90) * Math.PI / 180;
        return Qt.point(48 + 18 * Math.cos(radians), 48 + 18 * Math.sin(radians));
    }

    function test_circularDrawsTheValue_data() {
        return [
            {
                tag: "0",
                value: 0,
                drawn: [],
                empty: [2, 90, 180, 270, 358]
            },
            {
                tag: "25",
                value: 0.25,
                drawn: [4, 45, 86],
                empty: [96, 180, 270, 354]
            },
            {
                tag: "50",
                value: 0.5,
                drawn: [4, 90, 176],
                empty: [186, 270, 354]
            },
            {
                tag: "100",
                value: 1,
                drawn: [4, 90, 180, 270, 356],
                empty: []
            }
        ];
    }

    // From twelve o'clock, clockwise, with butt ends (progress_indicator.dart:693-700, 722,
    // 774)
    function test_circularDrawsTheValue(data) {
        const scene = createCircular();
        scene.ring.value = data.value;
        waitForRendering(scene);
        const ratio = scene.Screen.devicePixelRatio;
        const image = grabImage(scene);
        const colorAt = position => image.pixel(Math.floor(position.x * ratio), Math.floor(position.y * ratio));
        for (const angle of data.drawn)
            compare(colorAt(onRing(angle)), "#6750a4", "at " + angle);
        for (const angle of data.empty)
            compare(colorAt(onRing(angle)), "#ffffff", "at " + angle);
        // nothing in the middle and nothing outside of the stroke
        compare(colorAt(Qt.point(48, 48)), "#ffffff");
        compare(colorAt(Qt.point(48 + 13, 48)), "#ffffff");
        compare(colorAt(Qt.point(48 + 23, 48)), "#ffffff");
    }

    function test_circularValueThroughFromAndTo() {
        const scene = createCircular();
        const ring = scene.ring;
        ring.from = 0;
        ring.to = 200;
        ring.value = 100;
        compare(ring.position, 0.5);
        ring.value = 500;
        compare(ring.value, 200);
        compare(ring.position, 1);
        waitForRendering(scene);
        const ratio = scene.Screen.devicePixelRatio;
        const image = grabImage(scene);
        const at = onRing(270);
        compare(image.pixel(Math.floor(at.x * ratio), Math.floor(at.y * ratio)), "#6750a4");
    }

    function test_circularTrack() {
        const scene = createCircular();
        scene.ring.value = 0.25;
        scene.ring.backgroundColor = "#00ff00";
        waitForRendering(scene);
        const ratio = scene.Screen.devicePixelRatio;
        const image = grabImage(scene);
        const colorAt = position => image.pixel(Math.floor(position.x * ratio), Math.floor(position.y * ratio));
        // the arc over the full circle of the track
        compare(colorAt(onRing(45)), "#6750a4");
        compare(colorAt(onRing(135)), "#00ff00");
        compare(colorAt(onRing(315)), "#00ff00");
        compare(colorAt(Qt.point(48, 48)), "#ffffff");
    }

    // Neither indicator is a stop of the keyboard focus or takes the pointer
    function test_noFocusStop() {
        const linear = createLinear();
        const circular = createCircular();
        compare(linear.bar.focusPolicy, Qt.NoFocus);
        compare(circular.ring.focusPolicy, Qt.NoFocus);
        verify(!linear.bar.activeFocusOnTab);
        verify(!circular.ring.activeFocusOnTab);
        verify(!linear.bar.Accessible.focusable);
        verify(!circular.ring.Accessible.focusable);
        compare(linear.bar.Accessible.role, Accessible.ProgressBar);
        compare(circular.ring.Accessible.role, Accessible.ProgressBar);
        linear.bar.indeterminate = true;
        circular.ring.indeterminate = true;
        compare(linear.bar.Accessible.role, Accessible.Indicator);
        compare(circular.ring.Accessible.role, Accessible.Indicator);
    }

    Component {
        id: linearComponent

        LinearScene {}
    }

    Component {
        id: circularComponent

        CircularScene {}
    }
}
