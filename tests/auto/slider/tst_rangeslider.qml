// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's RangeSlider at rest: its size, the parts of the track, the tick marks and the
// thumbs in both themes, with the numbers of the source (range_slider.dart,
// range_slider_parts.dart). What moves and what it tells is tested in
// tst_rangeslidermotion.cpp and tst_rangesliderinput.cpp.
TestCase {
    id: testCase

    function createStage(): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        stage.Theme.platform = Theme.MacOS;
        stage.Theme.brightness = Theme.Light;
        return stage;
    }

    function near(a: color, b: color): bool {
        return Math.abs(a.r - b.r) < 0.02 && Math.abs(a.g - b.g) < 0.02 && Math.abs(a.b - b.b) < 0.02;
    }

    // A translucent color over an opaque one
    function over(front: color, share: real, back: color): color {
        return Qt.rgba(front.r * share + back.r * (1 - share), front.g * share + back.g * (1 - share), front.b * share + back.b * (1 - share), 1);
    }

    // 144 + 48 wide and 48 high (range_slider.dart:1087, 1682-1698)
    function test_size() {
        const control = createStage().control;
        compare(control.implicitWidth, 192);
        compare(control.implicitHeight, 48);
        control.stepSize = 0.1;
        control.startLabel = "a long label for a value";
        control.setValues(0.9, 1);
        compare(control.implicitWidth, 192);
        compare(control.implicitHeight, 48);
        compare(control.height, 48);
        compare(control.width, 248);
    }

    // RoundedRectRangeSliderTrackShape (range_slider_parts.dart:640-689), from 24 to 224
    function test_track_data(): var {
        return [
            {
                tag: "whole range",
                first: 0,
                second: 1,
                left: 24,
                right: 224
            },
            {
                tag: "part",
                first: 0.2,
                second: 0.7,
                left: 64,
                right: 164
            },
            {
                tag: "together",
                first: 0.4,
                second: 0.4,
                left: 104,
                right: 104
            },
            {
                tag: "mirrored",
                first: 0.2,
                second: 0.7,
                mirrored: true,
                left: 84,
                right: 184
            }
        ];
    }

    function test_track(data: var) {
        const stage = createStage();
        stage.LayoutMirroring.enabled = data.mirrored ?? false;
        stage.LayoutMirroring.childrenInherit = true;
        const control = stage.control;
        control.setValues(data.first, data.second);
        const track = control.background as RangeSliderTrack;
        fuzzyCompare(track.leftItem.x, 24, 1e-6);
        fuzzyCompare(track.leftItem.width, data.left - 24, 1e-6);
        fuzzyCompare(track.rightItem.x, data.right, 1e-6);
        fuzzyCompare(track.rightItem.width, 224 - data.right, 1e-6);
        for (const item of [track.leftItem, track.rightItem]) {
            compare(item.y, 22);
            compare(item.height, 4);
        }
        fuzzyCompare(track.activeItem.x, data.left - 2, 1e-6);
        fuzzyCompare(track.activeItem.width, data.right - data.left + 4, 1e-6);
        compare(track.activeItem.y, 21);
        compare(track.activeItem.height, 6);
        compare((track.activeItem as Rectangle).radius, 2);
        const first = data.mirrored ? data.right : data.left;
        const second = data.mirrored ? data.left : data.right;
        fuzzyCompare(control.firstThumbItem.x + 10, first, 1e-6);
        fuzzyCompare(control.secondThumbItem.x + 10, second, 1e-6);
        compare(control.firstThumbItem.width, 20);
        compare(control.secondThumbItem.y, 14);
    }

    // Only the ones between the thumbs are active (range_slider_parts.dart:753-762)
    function test_ticks_data(): var {
        return [
            {
                tag: "left to right",
                mirrored: false
            },
            {
                tag: "mirrored",
                mirrored: true
            }
        ];
    }

    function test_ticks(data: var) {
        const stage = createStage();
        stage.LayoutMirroring.enabled = data.mirrored;
        stage.LayoutMirroring.childrenInherit = true;
        const control = stage.control;
        const track = control.background as RangeSliderTrack;
        compare(track.ticks.count, 0);
        control.stepSize = 0.25;
        control.setValues(0, 0.75);
        control.settle();
        compare(track.ticks.count, 5);
        for (let i = 0; i < 5; ++i) {
            const tick = track.ticks.itemAt(i) as Rectangle;
            fuzzyCompare(tick.x + 1, 26 + 49 * (data.mirrored ? 4 - i : i), 1e-6);
            compare(tick.width, 2);
            compare(tick.color, i === 1 || i === 2 ? control.motion.activeTickColor : control.motion.inactiveTickColor);
        }
        // too close to each other
        control.stepSize = 0.01;
        compare(track.ticks.count, 0);
    }

    // Values from outside between two steps are shown at the next ones and stay the app's
    function test_valuesBetweenSteps() {
        const control = createStage().control;
        control.stepSize = 0.25;
        control.setValues(0.3, 0.7);
        control.settle();
        compare(control.first.value, 0.3);
        compare(control.second.value, 0.7);
        compare(control.motion.firstShown, 0.25);
        compare(control.motion.secondShown, 0.75);
    }

    // Compose moves its thumbs without the motion scheme, so there is no difference
    function test_expressiveIsTheSame() {
        const stage = createStage();
        const control = stage.control;
        control.setValues(0.2, 0.7);
        waitForRendering(stage);
        const before = grabImage(stage);
        stage.Theme.designSystem = Theme.Material3Expressive;
        waitForRendering(stage);
        verify(grabImage(stage).equals(before));
        compare(control.implicitWidth, 192);
        compare(control.implicitHeight, 48);
    }

    function test_pixels_data(): var {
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

    function test_pixels(data: var) {
        const stage = createStage();
        stage.Theme.brightness = data.brightness;
        const scheme = stage.Theme.colorScheme;
        const control = stage.control;
        control.setValues(0.4, 0.7);
        waitForRendering(stage);
        let image = grabImage(stage);
        const inactive = over(scheme.primary, 0.24, scheme.surface);
        verify(near(Pixels.at(image, stage, 104, 24), scheme.primary), "first thumb");
        verify(near(Pixels.at(image, stage, 164, 24), scheme.primary), "second thumb");
        verify(near(Pixels.at(image, stage, 134, 22), scheme.primary), "active track");
        verify(near(Pixels.at(image, stage, 60, 24), inactive), "left inactive track");
        verify(near(Pixels.at(image, stage, 200, 24), inactive), "right inactive track");
        verify(near(Pixels.at(image, stage, 134, 19), scheme.surface), "above the track");

        control.enabled = false;
        control.settle();
        waitForRendering(stage);
        image = grabImage(stage);
        verify(near(Pixels.at(image, stage, 104, 24), over(scheme.onSurface, 0.38, scheme.surface)), "disabled thumb");
        verify(near(Pixels.at(image, stage, 134, 24), over(scheme.onSurface, 0.32, scheme.surface)), "disabled active track");
        verify(near(Pixels.at(image, stage, 60, 24), over(scheme.onSurface, 0.12, scheme.surface)), "disabled inactive track");
    }

    name: "RangeSlider"
    when: windowShown
    width: 300
    height: 200

    component Stage: Item {
        id: stage

        property alias control: control

        width: 248
        height: 48

        Rectangle {
            anchors.fill: parent
            color: stage.Theme.colorScheme.surface
        }

        RangeSlider {
            id: control

            width: parent.width
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
