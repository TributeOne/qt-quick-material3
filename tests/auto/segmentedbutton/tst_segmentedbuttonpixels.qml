// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtTest
import Material3
import "../pixels.js" as Pixels

// The pixels of SegmentedButton that tell its parts apart: the divider between two
// segments, the rounded end of the fill inside the outline, and the outline itself. In a
// real window only; the offscreen platform draws no shaders (the outline is one), so this
// file skips there. Sizes and colors are tested offscreen in tst_segmentedbutton.qml.
TestCase {
    id: testCase

    // The two segments of 150.5 put the divider on the boundary at 150.5, so that the
    // line of 1 covers the pixel from 150 to 151 at every device pixel ratio
    component TestScene: Item {
        property alias button: sceneButton

        anchors.fill: parent
        Theme.platform: Theme.IOS
        Theme.brightness: Theme.Light

        Rectangle {
            anchors.fill: parent
            color: "white"
        }

        SegmentedButton {
            id: sceneButton

            x: 20
            y: 20
            width: 301
            selected: [0]

            ButtonSegment {
                label: "Day"
            }

            ButtonSegment {
                label: "Week"
            }
        }
    }

    // Qt Quick Test runs the test functions after a skip in initTestCase (Qt 6.11.3,
    // QtTest/TestCase.qml: only a failure there stops them), so init() skips each one too
    function initTestCase() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card");
    }

    function init() {
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card");
        mouseMove(testCase, 395, 395);
    }

    function closeTo(actual: color, expected: color, limit: real): bool {
        return Math.abs(actual.r - expected.r) <= limit && Math.abs(actual.g - expected.g) <= limit && Math.abs(actual.b - expected.b) <= limit;
    }

    function test_dividerAndEnds() {
        const scene = createTemporaryObject(sceneComponent, testCase) as TestScene;
        verify(scene);
        waitForRendering(scene);
        const button = scene.button;
        compare(button.height, 48);
        const scheme = button.Theme.colorScheme;
        const image = grabImage(button);
        const exact = 1.5 / 255;
        // the middle of the outline, 4 + 20 below the top
        const middle = 24.5;

        // the divider, in the outline's color, between the selected fill and nothing
        // (segmented_button.dart:1137-1145)
        verify(closeTo(Pixels.at(image, button, 150.5, middle), scheme.outline, exact), "divider " + Pixels.at(image, button, 150.5, middle));
        verify(closeTo(Pixels.at(image, button, 148.5, middle), scheme.secondaryContainer, exact), "selected fill " + Pixels.at(image, button, 148.5, middle));
        verify(closeTo(Pixels.at(image, button, 152.5, middle), "white", exact), "unselected segment " + Pixels.at(image, button, 152.5, middle));
        // from the outline's top to its bottom, not into the tap target's padding
        verify(closeTo(Pixels.at(image, button, 150.5, 4.5), scheme.outline, exact), "divider top");
        verify(closeTo(Pixels.at(image, button, 150.5, 43.5), scheme.outline, exact), "divider bottom");
        verify(closeTo(Pixels.at(image, button, 150.5, 3.5), "white", exact), "above the outline");
        verify(closeTo(Pixels.at(image, button, 150.5, 44.5), "white", exact), "below the outline");

        // the rounded left end: the fill inside the stroke, nothing in the corner outside
        // the stadium (segmented_button.dart:1085-1103)
        verify(closeTo(Pixels.at(image, button, 20.5, middle), scheme.secondaryContainer, exact), "fill at the end");
        verify(closeTo(Pixels.at(image, button, 2.5, 6.5), "white", exact), "corner " + Pixels.at(image, button, 2.5, 6.5));
        // the straight edges of the outline: the stroke in the outline's color, the fill
        // right below it
        verify(closeTo(Pixels.at(image, button, 75.5, 4.5), scheme.outline, exact), "top stroke " + Pixels.at(image, button, 75.5, 4.5));
        verify(closeTo(Pixels.at(image, button, 75.5, 5.5), scheme.secondaryContainer, exact), "fill below the stroke");
        verify(closeTo(Pixels.at(image, button, 225.5, 43.5), scheme.outline, exact), "bottom stroke");
        // the leftmost point of the stadium: nearly all stroke
        verify(closeTo(Pixels.at(image, button, 0.5, middle), scheme.outline, 8 / 255), "left end " + Pixels.at(image, button, 0.5, middle));
    }

    name: "SegmentedButtonPixels"
    when: windowShown
    width: 400
    height: 400
    visible: true

    Component {
        id: sceneComponent

        TestScene {}
    }
}
