// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// The style's Slider at rest: its size, the parts of the track, the tick marks and the thumb
// in both themes, with the numbers of the source (slider.dart, slider_parts.dart). What moves
// and what it tells is tested in tst_slidermotion.cpp and tst_sliderinput.cpp.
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

    // 144 + 48 wide and 48 high (slider.dart:1254, 1779-1793), whatever the value is
    function test_size() {
        const control = createStage().control;
        compare(control.implicitWidth, 192);
        compare(control.implicitHeight, 48);
        control.stepSize = 0.1;
        control.label = "a long label for a value";
        control.value = 1;
        compare(control.implicitWidth, 192);
        compare(control.implicitHeight, 48);
        compare(control.height, 48);
        compare(control.width, 248);
    }

    // RoundedRectSliderTrackShape (slider_parts.dart:478-523), from 24 to 224: the parts end 2
    // beyond the center of the thumb
    function test_track_data(): var {
        return [
            {
                tag: "start",
                value: 0,
                activeVisible: false,
                inactiveX: 22,
                inactiveWidth: 202
            },
            {
                tag: "middle",
                value: 0.4,
                activeVisible: true,
                activeX: 24,
                activeWidth: 82,
                inactiveX: 102,
                inactiveWidth: 122
            },
            {
                tag: "end",
                value: 1,
                activeVisible: true,
                activeX: 24,
                activeWidth: 202,
                inactiveWidth: 0
            },
            {
                tag: "mirrored",
                value: 0.4,
                mirrored: true,
                activeVisible: true,
                activeX: 142,
                activeWidth: 82,
                inactiveX: 24,
                inactiveWidth: 122
            }
        ];
    }

    function test_track(data: var) {
        const stage = createStage();
        stage.LayoutMirroring.enabled = data.mirrored ?? false;
        stage.LayoutMirroring.childrenInherit = true;
        const control = stage.control;
        control.value = data.value;
        const track = control.background as SliderTrack;
        compare(track.activeItem.visible, data.activeVisible);
        if (data.activeVisible) {
            fuzzyCompare(track.activeItem.x, data.activeX, 1e-6);
            fuzzyCompare(track.activeItem.width, data.activeWidth, 1e-6);
            compare(track.activeItem.y, 21);
            compare(track.activeItem.height, 6);
        }
        compare(track.inactiveItem.visible, data.inactiveWidth > 0);
        if (data.inactiveWidth > 0) {
            fuzzyCompare(track.inactiveItem.x, data.inactiveX, 1e-6);
            fuzzyCompare(track.inactiveItem.width, data.inactiveWidth, 1e-6);
            compare(track.inactiveItem.y, 22);
            compare(track.inactiveItem.height, 4);
        }
        // the thumb
        const center = 24 + 200 * (data.mirrored ? 1 - data.value : data.value);
        fuzzyCompare(control.thumbItem.x + 10, center, 1e-6);
        compare(control.thumbItem.width, 20);
        compare(control.thumbItem.y, 14);
    }

    function test_secondary() {
        const control = createStage().control;
        const item = (control.background as SliderTrack).secondaryItem;
        verify(!item.visible);
        control.value = 0.4;
        control.secondaryTrackValue = 0.7;
        verify(item.visible);
        fuzzyCompare(item.x, 104, 1e-6);
        fuzzyCompare(item.width, 60, 1e-6);
        compare(item.height, 4);
        // only beyond the thumb (slider_parts.dart:525-527)
        control.secondaryTrackValue = 0.3;
        verify(!item.visible);
        control.secondaryTrackValue = NaN;
        verify(!item.visible);
        // a negative value is a value
        control.from = -1;
        control.value = -0.8;
        control.secondaryTrackValue = -0.2;
        verify(item.visible);
        fuzzyCompare(item.x + item.width, 24 + 200 * 0.4, 1e-6);
    }

    // Half a track height less at each end for a discrete slider (slider.dart:1276-1284,
    // 1889-1915)
    function test_ticks() {
        const control = createStage().control;
        const track = control.background as SliderTrack;
        compare(track.ticks.count, 0);
        control.stepSize = 0.25;
        control.value = 0.5;
        tryVerify(() => !control.motion.animating);
        compare(track.ticks.count, 5);
        for (let i = 0; i < 5; ++i) {
            const tick = track.ticks.itemAt(i) as Rectangle;
            fuzzyCompare(tick.x + 1, 26 + 49 * i, 1e-6);
            compare(tick.y, 23);
            compare(tick.width, 2);
            compare(tick.color, i <= 2 ? control.motion.activeTickColor : control.motion.inactiveTickColor);
        }
        fuzzyCompare(control.thumbItem.x + 10, 26 + 98, 1e-6);
        // too close to each other
        control.stepSize = 0.01;
        compare(track.ticks.count, 0);
    }

    // A value from outside between two steps is shown at the next one and stays the app's
    function test_valueBetweenSteps() {
        const control = createStage().control;
        control.stepSize = 0.25;
        control.value = 0.3;
        tryVerify(() => !control.motion.animating);
        compare(control.value, 0.3);
        compare(control.motion.shownPosition, 0.25);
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
        control.value = 0.4;
        waitForRendering(stage);
        const image = grabImage(stage);
        verify(near(Pixels.at(image, stage, 104, 24), scheme.primary), "thumb");
        verify(near(Pixels.at(image, stage, 60, 22), scheme.primary), "active track");
        verify(near(Pixels.at(image, stage, 180, 24), scheme.surfaceContainerHighest), "inactive track");
        verify(near(Pixels.at(image, stage, 180, 19), scheme.surface), "above the track");
        verify(near(Pixels.at(image, stage, 12, 24), scheme.surface), "beside the track");
    }

    name: "Slider"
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

        Slider {
            id: control

            width: parent.width
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }
}
