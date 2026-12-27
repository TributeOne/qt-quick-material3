// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import QtTest
import Material3

// LinearWavyProgressIndicator and CircularWavyProgressIndicator as QML uses them: the
// defaults of the origin (compose material3: WavyProgressIndicator.kt, WP, with its tokens),
// their sizes, their colors in a light and a dark theme, what they draw for a value at rest,
// and the value through from and to. The numbers of the wave are tested in
// tst_wavyprogressgeometry.cpp, what moves in tst_wavyprogressmotion.cpp, and the indicators
// on a clock of the test in tst_wavyprogressanimation.cpp.
TestCase {
    id: testCase

    name: "WavyProgressIndicators"
    width: 400
    height: 300
    visible: true
    when: windowShown

    component LinearScene: Item {
        property alias bar: barItem

        width: 400
        height: 48
        Theme.brightness: Theme.Light

        LinearWavyProgressIndicator {
            id: barItem

            x: 20
            y: 19
        }
    }

    component CircularScene: Item {
        property alias ring: ringItem

        width: 96
        height: 96
        Theme.brightness: Theme.Light

        CircularWavyProgressIndicator {
            id: ringItem

            x: 24
            y: 24
        }
    }

    Component {
        id: linearComponent

        LinearScene {}
    }

    Component {
        id: circularComponent

        CircularScene {}
    }

    function createLinear(): LinearScene {
        return createTemporaryObject(linearComponent, testCase) as LinearScene;
    }

    function createCircular(): CircularScene {
        return createTemporaryObject(circularComponent, testCase) as CircularScene;
    }

    function rectOf(scene: Item, part: Item): rect {
        return part.mapToItem(scene, Qt.rect(0, 0, part.width, part.height));
    }

    // the shape an indicator draws its track and its line in
    function linearShape(bar: LinearWavyProgressIndicator): Shape {
        return bar.indicatorItem.children[0] as Shape;
    }

    function circularShape(ring: CircularWavyProgressIndicator): Shape {
        return ring.indicatorItem as Shape;
    }

    // its two strokes: the track first, then the line
    function strokeOf(shape: Shape, index: int): ShapePath {
        return shape.data[index] as ShapePath;
    }

    function pathOf(shape: Shape, index: int): string {
        return (testCase.strokeOf(shape, index).pathElements[0] as PathSvg).path;
    }

    // what an indicator keeps its time and its amplitude in, not for apps
    function linearMotion(bar: LinearWavyProgressIndicator): LinearWavyProgressMotion {
        for (const resource of bar.resources) {
            if (resource instanceof LinearWavyProgressMotion)
                return resource as LinearWavyProgressMotion;
        }
        return null;
    }

    function circularMotion(ring: CircularWavyProgressIndicator): CircularWavyProgressMotion {
        for (const resource of ring.resources) {
            if (resource instanceof CircularWavyProgressMotion)
                return resource as CircularWavyProgressMotion;
        }
        return null;
    }

    // An indicator that becomes indeterminate, or gets a value, begins as the origin's other
    // kind does, which is another component: with its amplitude, at once (compose material3:
    // internal/LinearWavyProgressModifiers.kt:333-335)
    function test_linearBecomesTheOtherKind() {
        const scene = createLinear();
        const bar = scene.bar;
        const motion = linearMotion(bar);
        verify(motion);
        bar.value = 0.05;
        compare(motion.shownAmplitude, 0);
        bar.indeterminate = true;
        compare(bar.amplitude, 1);
        compare(motion.shownAmplitude, 1);
        verify(motion.moving);
        // and with a value again: flat at once, and nothing moves
        bar.indeterminate = false;
        compare(bar.amplitude, 0);
        compare(motion.shownAmplitude, 0);
        verify(!motion.moving);
        compare(pathOf(linearShape(bar), 1), "M2 5Q7 5 12 5");
        compare(pathOf(linearShape(bar), 0), "M238 5L20 5");
        verify(bar.stopIndicatorItem);
        // with a value in the wave's range: the wave at once
        bar.indeterminate = true;
        bar.value = 0.5;
        bar.indeterminate = false;
        compare(motion.shownAmplitude, 1);
        verify(pathOf(linearShape(bar), 1).startsWith("M1.8564 6.0105Q"));
    }

    // compose material3: internal/CircularWavyProgressModifiers.kt:572-576
    function test_circularBecomesTheOtherKind() {
        const scene = createCircular();
        const ring = scene.ring;
        const motion = circularMotion(ring);
        verify(motion);
        ring.value = 0.05;
        compare(motion.shownAmplitude, 0);
        ring.indeterminate = true;
        compare(ring.amplitude, 1);
        compare(motion.shownAmplitude, 1);
        verify(motion.moving);
        compare(ring.indicatorItem.rotation, 90);
        ring.indeterminate = false;
        compare(ring.amplitude, 0);
        compare(motion.shownAmplitude, 0);
        verify(!motion.moving);
        compare(ring.indicatorItem.rotation, 0);
        ring.indeterminate = true;
        ring.value = 0.5;
        ring.indeterminate = false;
        compare(motion.shownAmplitude, 1);
    }

    function test_linearDefaults() {
        const scene = createLinear();
        const bar = scene.bar;
        // WP:463-466
        compare(bar.implicitWidth, 240);
        compare(bar.implicitHeight, 10);
        compare(bar.width, 240);
        compare(bar.height, 10);
        compare(bar.color, scene.Theme.colorScheme.primary); // WP:400-401
        compare(bar.trackColor, scene.Theme.colorScheme.secondaryContainer); // WP:404-405
        compare(bar.strokeWidth, 4); // WP:408-417
        compare(bar.trackStrokeWidth, 4); // WP:432-441
        compare(bar.gapSize, 4); // WP:481
        compare(bar.stopSize, 4); // WP:469
        compare(bar.wavelength, 40); // WP:456
        compare(bar.waveSpeed, 40); // WP:109
        compare(bar.amplitude, 0); // WP:490-497, at the value 0
        verify(bar.clip); // WP:125
        // Qt's ProgressBar
        compare(bar.value, 0);
        compare(bar.from, 0);
        compare(bar.to, 1);
        verify(!bar.indeterminate);
        verify(!bar.activeFocusOnTab);
        // the parts
        compare(rectOf(scene, bar.indicatorItem), Qt.rect(20, 19, 240, 10));
        verify(bar.stopIndicatorItem);
        // 4 wide at the end of the track, in the middle of the height
        compare(rectOf(scene, bar.stopIndicatorItem), Qt.rect(20 + 236, 19 + 3, 4, 4));
        compare((bar.stopIndicatorItem as Rectangle).radius, 2);
        // the two strokes have round caps and no fill
        const shape = linearShape(bar);
        compare(shape.preferredRendererType, Shape.CurveRenderer);
        for (const index of [0, 1]) {
            compare(strokeOf(shape, index).capStyle, ShapePath.RoundCap);
            compare(strokeOf(shape, index).strokeWidth, 4);
            compare(strokeOf(shape, index).fillColor, "#00000000");
        }
    }

    function test_linearIndeterminateDefaults() {
        const scene = createLinear();
        const bar = scene.bar;
        bar.indeterminate = true;
        compare(bar.wavelength, 20); // WP:459-460
        compare(bar.waveSpeed, 20); // WP:179
        compare(bar.amplitude, 1); // WP:177
        compare(bar.stopIndicatorItem, null);
        compare(bar.implicitWidth, 240);
        compare(bar.implicitHeight, 10);
        // at its start: the track alone
        compare(pathOf(linearShape(bar), 0), "M238 5L2 5");
        compare(pathOf(linearShape(bar), 1), "");
    }

    function test_linearAmplitudeFollowsTheValue_data() {
        // WP:490-497: flat up to a tenth and from 95 percent on
        return [
            {
                tag: "0",
                value: 0,
                amplitude: 0
            },
            {
                tag: "0.1",
                value: 0.1,
                amplitude: 0
            },
            {
                tag: "0.11",
                value: 0.11,
                amplitude: 1
            },
            {
                tag: "0.5",
                value: 0.5,
                amplitude: 1
            },
            {
                tag: "0.94",
                value: 0.94,
                amplitude: 1
            },
            {
                tag: "0.95",
                value: 0.95,
                amplitude: 0
            },
            {
                tag: "1",
                value: 1,
                amplitude: 0
            },
            {
                tag: "100 of 0 to 200",
                from: 0,
                to: 200,
                value: 100,
                amplitude: 1
            },
            {
                tag: "190 of 0 to 200",
                from: 0,
                to: 200,
                value: 190,
                amplitude: 0
            },
            {
                tag: "-5 of -10 to 10",
                from: -10,
                to: 10,
                value: -5,
                amplitude: 1
            }
        ];
    }

    function test_linearAmplitudeFollowsTheValue(data) {
        const scene = createLinear();
        if (data.to !== undefined) {
            scene.bar.from = data.from;
            scene.bar.to = data.to;
        }
        scene.bar.value = data.value;
        compare(scene.bar.amplitude, data.amplitude);
        const ring = createCircular().ring;
        if (data.to !== undefined) {
            ring.from = data.from;
            ring.to = data.to;
        }
        ring.value = data.value;
        compare(ring.amplitude, data.amplitude);
    }

    function test_linearColors_data() {
        // the baseline scheme's primary and secondaryContainer
        return [
            {
                tag: "light",
                brightness: Theme.Light,
                color: "#6750a4",
                trackColor: "#e8def8"
            },
            {
                tag: "dark",
                brightness: Theme.Dark,
                color: "#d0bcff",
                trackColor: "#4a4458"
            }
        ];
    }

    function test_linearColors(data) {
        const scene = createLinear();
        const bar = scene.bar;
        scene.Theme.brightness = data.brightness;
        compare(bar.color, data.color);
        compare(bar.trackColor, data.trackColor);
        const shape = linearShape(bar);
        compare(strokeOf(shape, 0).strokeColor, data.trackColor);
        compare(strokeOf(shape, 1).strokeColor, data.color);
        // the stop indicator has the color of the line
        // (compose material3: internal/LinearWavyProgressModifiers.kt:545)
        compare((bar.stopIndicatorItem as Rectangle).color, data.color);
        bar.color = "#ff0000";
        bar.trackColor = "#00ff00";
        compare(strokeOf(shape, 0).strokeColor, "#00ff00");
        compare(strokeOf(shape, 1).strokeColor, "#ff0000");
        compare((bar.stopIndicatorItem as Rectangle).color, "#ff0000");
    }

    function test_linearAtAValue_data() {
        // Flat lines, at values where the amplitude is 0: the caps are 2 wide, the gap 4.
        // The stop indicator shrinks from 0.975 on
        // (compose material3: internal/LinearWavyProgressModifiers.kt:748-752).
        return [
            {
                tag: "0",
                value: 0,
                track: "M238 5L2 5",
                line: "",
                stop: Qt.rect(236, 3, 4, 4)
            },
            {
                tag: "0.05",
                value: 0.05,
                track: "M238 5L20 5",
                line: "M2 5Q7 5 12 5",
                stop: Qt.rect(236, 3, 4, 4)
            },
            {
                tag: "0.1",
                value: 0.1,
                track: "M238 5L32 5",
                line: "M2 5Q13 5 24 5",
                stop: Qt.rect(236, 3, 4, 4)
            },
            {
                tag: "0.95",
                value: 0.95,
                track: "M238 5L236 5",
                line: "M2 5Q115 5 228 5",
                stop: Qt.rect(236, 3, 4, 4)
            },
            {
                tag: "0.98",
                value: 0.98,
                track: "",
                line: "M2 5Q118.6 5 235.2 5",
                stop: Qt.rect(237.2, 3.6, 2.8, 2.8)
            },
            {
                tag: "1",
                value: 1,
                track: "",
                line: "M2 5Q120 5 238 5",
                stop: null
            }
        ];
    }

    function test_linearAtAValue(data) {
        const scene = createLinear();
        const bar = scene.bar;
        bar.value = data.value;
        compare(bar.amplitude, 0);
        compare(pathOf(linearShape(bar), 0), data.track);
        compare(pathOf(linearShape(bar), 1), data.line);
        if (data.stop === null) {
            compare(bar.stopIndicatorItem, null);
        } else {
            const stop = rectOf(bar, bar.stopIndicatorItem);
            fuzzyCompare(stop.x, data.stop.x, 1e-9);
            fuzzyCompare(stop.y, data.stop.y, 1e-9);
            fuzzyCompare(stop.width, data.stop.width, 1e-9);
            fuzzyCompare(stop.height, data.stop.height, 1e-9);
        }
    }

    function test_linearSizes_data() {
        // at the value 0.05, flat: the line ends at a twentieth of the width, the track
        // begins a gap and two caps after it and ends a cap before the end
        return [
            {
                tag: "240 by 10",
                width: 240,
                height: 10,
                track: "M238 5L20 5",
                line: "M2 5Q7 5 12 5"
            },
            {
                tag: "333 by 10",
                width: 333,
                height: 10,
                track: "M331 5L24.65 5",
                line: "M2 5Q9.325 5 16.65 5"
            },
            {
                tag: "100 by 24",
                width: 100,
                height: 24,
                track: "M98 12L12 12",
                line: "M2 12Q3.5 12 5 12"
            },
            {
                tag: "a stroke of 6 and a track of 8",
                width: 240,
                height: 14,
                strokeWidth: 6,
                trackStrokeWidth: 8,
                track: "M236 7L24 7",
                line: "M4 7Q8 7 12 7"
            },
            {
                tag: "a gap of 10",
                width: 240,
                height: 10,
                gapSize: 10,
                track: "M238 5L26 5",
                line: "M2 5Q7 5 12 5"
            }
        ];
    }

    function test_linearSizes(data) {
        const scene = createLinear();
        const bar = scene.bar;
        bar.width = data.width;
        bar.height = data.height;
        if (data.strokeWidth !== undefined) {
            bar.strokeWidth = data.strokeWidth;
            bar.trackStrokeWidth = data.trackStrokeWidth;
        }
        if (data.gapSize !== undefined)
            bar.gapSize = data.gapSize;
        bar.value = 0.05;
        compare(pathOf(linearShape(bar), 0), data.track);
        compare(pathOf(linearShape(bar), 1), data.line);
        compare(rectOf(bar, bar.indicatorItem), Qt.rect(0, 0, data.width, data.height));
        compare(strokeOf(linearShape(bar), 0).strokeWidth, bar.trackStrokeWidth);
        compare(strokeOf(linearShape(bar), 1).strokeWidth, bar.strokeWidth);
    }

    // The stop indicator is never thicker than the track, and lies a quarter of the track
    // further in when it is thinner (compose material3:
    // internal/LinearWavyProgressModifiers.kt:737-747)
    function test_linearStopSize() {
        const scene = createLinear();
        const bar = scene.bar;
        bar.stopSize = 10;
        compare(rectOf(bar, bar.stopIndicatorItem), Qt.rect(236, 3, 4, 4));
        bar.stopSize = 2;
        compare(rectOf(bar, bar.stopIndicatorItem), Qt.rect(240 - 2 - 1, 4, 2, 2));
        bar.stopSize = 0;
        compare(bar.stopIndicatorItem, null);
    }

    // with a value in the wave's range the line is a wave at once: an indicator is made
    // with its amplitude
    function test_linearWaveAtItsCreation() {
        const scene = createLinear();
        const bar = scene.bar;
        const made = createTemporaryObject(wavyLinear, scene) as LinearWavyProgressIndicator;
        compare(made.amplitude, 1);
        const line = pathOf(linearShape(made), 1);
        // from the cap to the head at 120, as curves: the first one of the six begins near 2
        verify(line.startsWith("M1.8564 6.0105Q"), line);
        verify(line.endsWith(" 120 5"), line);
        compare(line.split("Q").length - 1, 6);
        compare(pathOf(linearShape(made), 0), "M238 5L128 5");
        // an amplitude of an app's own
        bar.amplitude = 0.5;
        bar.value = 0.5;
        compare(bar.amplitude, 0.5);
    }

    Component {
        id: wavyLinear

        LinearWavyProgressIndicator {
            value: 0.5
        }
    }

    // In a right-to-left layout the picture is turned by half a turn
    // (compose material3: internal/LinearWavyProgressModifiers.kt:522)
    function test_linearMirrored() {
        const scene = createLinear();
        const bar = scene.bar;
        compare(bar.indicatorItem.rotation, 0);
        bar.LayoutMirroring.enabled = true;
        compare(bar.indicatorItem.rotation, 180);
        compare(bar.indicatorItem.transformOrigin, Item.Center);
    }

    function test_circularDefaults() {
        const scene = createCircular();
        const ring = scene.ring;
        // WP:472
        compare(ring.implicitWidth, 48);
        compare(ring.implicitHeight, 48);
        compare(ring.width, 48);
        compare(ring.height, 48);
        compare(ring.color, scene.Theme.colorScheme.primary); // WP:400-401
        compare(ring.trackColor, scene.Theme.colorScheme.secondaryContainer); // WP:404-405
        compare(ring.strokeWidth, 4); // WP:420-429
        compare(ring.trackStrokeWidth, 4); // WP:444-453
        compare(ring.gapSize, 4); // WP:487
        compare(ring.wavelength, 15); // WP:475
        compare(ring.waveSpeed, 15); // WP:291
        compare(ring.amplitude, 0);
        verify(!ring.clip);
        compare(ring.value, 0);
        verify(!ring.indeterminate);
        verify(!ring.activeFocusOnTab);
        compare(rectOf(scene, ring.indicatorItem), Qt.rect(24, 24, 48, 48));
        compare(ring.indicatorItem.rotation, 0);
        const shape = circularShape(ring);
        compare(shape.preferredRendererType, Shape.CurveRenderer);
        for (const index of [0, 1]) {
            compare(strokeOf(shape, index).capStyle, ShapePath.RoundCap);
            compare(strokeOf(shape, index).strokeWidth, 4);
            compare(strokeOf(shape, index).fillColor, "#00000000");
        }
        // at the value 0: the whole track and no arc
        compare(pathOf(shape, 1), "");
        verify(pathOf(shape, 0).startsWith("M"));
    }

    function test_circularIndeterminateDefaults() {
        const scene = createCircular();
        const ring = scene.ring;
        ring.indeterminate = true;
        compare(ring.wavelength, 15);
        compare(ring.waveSpeed, 15); // WP:362
        compare(ring.amplitude, 1); // WP:360
        // turned by a quarter at its start
        // (compose material3: internal/CircularWavyProgressModifiers.kt:857)
        compare(ring.indicatorItem.rotation, 90);
        compare(ring.indicatorItem.transformOrigin, Item.Center);
        // a tenth of the circle (compose material3: ProgressIndicator.kt:1069)
        verify(pathOf(circularShape(ring), 1).startsWith("M"));
        verify(pathOf(circularShape(ring), 0).startsWith("M"));
    }

    function test_circularColors_data() {
        return test_linearColors_data();
    }

    function test_circularColors(data) {
        const scene = createCircular();
        const ring = scene.ring;
        scene.Theme.brightness = data.brightness;
        compare(ring.color, data.color);
        compare(ring.trackColor, data.trackColor);
        const shape = circularShape(ring);
        compare(strokeOf(shape, 0).strokeColor, data.trackColor);
        compare(strokeOf(shape, 1).strokeColor, data.color);
        ring.color = "#ff0000";
        ring.trackColor = "#00ff00";
        compare(strokeOf(shape, 0).strokeColor, "#00ff00");
        compare(strokeOf(shape, 1).strokeColor, "#ff0000");
    }

    function test_circularAtAValue_data() {
        return [
            {
                tag: "0",
                value: 0,
                arc: false,
                track: true
            },
            {
                tag: "0.05",
                value: 0.05,
                arc: true,
                track: true
            },
            {
                tag: "0.5",
                value: 0.5,
                arc: true,
                track: true
            },
            {
                // no room for a track between the two gaps
                tag: "0.9",
                value: 0.9,
                arc: true,
                track: false
            },
            {
                tag: "1",
                value: 1,
                arc: true,
                track: false
            }
        ];
    }

    function test_circularAtAValue(data) {
        const scene = createCircular();
        const ring = scene.ring;
        ring.value = data.value;
        const shape = circularShape(ring);
        compare(pathOf(shape, 1) !== "", data.arc);
        compare(pathOf(shape, 0) !== "", data.track);
        if (data.arc) {
            // the arc begins at twelve o'clock: in the middle of the width, near the top
            const start = pathOf(shape, 1).substring(1).split("C")[0].split(" ");
            fuzzyCompare(Number(start[0]), 24, 0.5);
            verify(Number(start[1]) >= 2 && Number(start[1]) < 3.5, start[1]);
        }
    }

    function test_circularSizes_data() {
        // the number of curves in the whole track tells the number of waves round the
        // circle: round(2 pi (size / 2 - stroke / 2) / wavelength), at least five
        // (compose material3: internal/CircularWavyProgressModifiers.kt:1341-1342)
        return [
            {
                tag: "48: 9 waves",
                size: 48,
                wavelength: 15,
                waves: 9
            },
            {
                tag: "96: 19 waves",
                size: 96,
                wavelength: 15,
                waves: 19
            },
            {
                tag: "48 with a wavelength of 25: 6 waves",
                size: 48,
                wavelength: 25,
                waves: 6
            },
            {
                tag: "24: 5 waves, the fewest",
                size: 24,
                wavelength: 15,
                waves: 5
            }
        ];
    }

    function test_circularSizes(data) {
        const scene = createCircular();
        const ring = scene.ring;
        ring.width = data.size;
        ring.height = data.size;
        ring.wavelength = data.wavelength;
        compare(rectOf(ring, ring.indicatorItem), Qt.rect(0, 0, data.size, data.size));
        // the circle of the track is an arc for each wave, and the first one is cut in two
        // where the path begins
        const curves = pathOf(circularShape(ring), 0).split("C").length - 1;
        compare(curves, data.waves + 1);
    }
}
