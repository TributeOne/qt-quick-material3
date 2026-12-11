// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtTest
import Material3

// StateLayer as QML uses it: its properties, and that it rests while nothing moves. What
// it draws at which moment is tested in tst_statelayer.cpp, on a clock of the test.
TestCase {
    id: testCase

    // A layer in the window itself, beside the test case: a TestCase is not visible, and
    // an item below it would not be part of what the window draws.
    function createLayer(properties: var): StateLayer {
        return createTemporaryObject(layerComponent, testCase.parent, properties) as StateLayer;
    }

    // The red in the middle of the layer's picture, which has the pixels of the screen
    function redAtMiddle(layer: StateLayer): int {
        const image = grabImage(layer);
        return image.red(Math.floor(image.width / 2), Math.floor(image.height / 2));
    }

    function test_defaults() {
        const layer = createLayer({});
        verify(layer);
        compare(layer.color, Qt.rgba(0, 0, 0, 0));
        verify(!layer.hovered);
        verify(!layer.focused);
        verify(!layer.pressed);
        // the middle of the item, where a press without a place begins
        compare(layer.pressX, 60);
        compare(layer.pressY, 40);
        compare(layer.radius, 0);
        compare(layer.hoverOpacity, StateLayers.hoverOpacity);
        compare(layer.focusOpacity, StateLayers.focusOpacity);
        compare(layer.pressedOpacity, StateLayers.pressedOpacity);
    }

    function test_cornersFollowRadius() {
        const layer = createLayer({
            radius: 12,
            bottomRightRadius: 3
        });
        compare(layer.topLeftRadius, 12);
        compare(layer.topRightRadius, 12);
        compare(layer.bottomLeftRadius, 12);
        compare(layer.bottomRightRadius, 3);
        layer.radius = 20;
        compare(layer.topLeftRadius, 20);
        compare(layer.bottomRightRadius, 3);
    }

    function test_drawsItsStates() {
        const layer = createLayer({
            color: "#000000"
        });
        compare(redAtMiddle(layer), 255);

        // hovered: 0.08 of black on the white window, 255 - 20, once the fade is over
        layer.hovered = true;
        tryVerify(() => Math.abs(redAtMiddle(layer) - 235) <= 1);
        // the opacity of a component that differs
        layer.hoverOpacity = 0.2;
        tryVerify(() => Math.abs(redAtMiddle(layer) - 204) <= 1);
        layer.hovered = false;
        tryVerify(() => redAtMiddle(layer) === 255);

        // a press and its release leave nothing behind
        layer.pressX = 10;
        layer.pressY = 10;
        layer.pressed = true;
        tryVerify(() => redAtMiddle(layer) < 255);
        layer.pressed = false;
        tryVerify(() => redAtMiddle(layer) === 255);
    }

    function test_cancel() {
        const layer = createLayer({
            color: "#000000",
            pressed: true
        });
        tryVerify(() => redAtMiddle(layer) < 255);
        layer.cancel();
        layer.pressed = false;
        tryVerify(() => redAtMiddle(layer) === 255);
    }

    function test_disabled() {
        const layer = createLayer({
            color: "#000000",
            hovered: true
        });
        tryVerify(() => Math.abs(redAtMiddle(layer) - 235) <= 1);
        layer.enabled = false;
        compare(redAtMiddle(layer), 255);
    }

    // An idle layer must not keep the window drawing: no frame is swapped while nothing
    // changes, neither before anything was shown nor while a state is shown and its fade
    // is over.
    function test_restsWhenNothingMoves() {
        const layer = createLayer({
            color: "#000000"
        });
        const view = testCase.Window.window;
        verify(view);
        frames.target = view;
        wait(100);
        frames.clear();
        wait(300);
        compare(frames.count, 0);

        layer.hovered = true;
        tryVerify(() => frames.count > 0);
        // the fade takes 50 ms
        wait(200);
        frames.clear();
        wait(300);
        compare(frames.count, 0);

        layer.hovered = false;
        tryVerify(() => frames.count > 0);
        wait(200);
        frames.clear();
        wait(300);
        compare(frames.count, 0);
    }

    name: "StateLayer"
    when: windowShown
    width: 200
    height: 200

    Component {
        id: layerComponent

        StateLayer {
            width: 120
            height: 80
        }
    }

    SignalSpy {
        id: frames

        signalName: "frameSwapped"
    }
}
