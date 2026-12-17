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
        compare(layer.rippleColor, layer.color);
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

    // The ripple has the layer's color until it is given one of its own
    function test_rippleColorFollowsColor() {
        const layer = createLayer({
            color: "#204080"
        });
        compare(layer.rippleColor, Qt.color("#204080"));
        layer.color = "#c08040";
        compare(layer.rippleColor, Qt.color("#c08040"));
        layer.rippleColor = "#66c8c8c8";
        layer.color = "#000000";
        compare(layer.rippleColor, Qt.color("#66c8c8c8"));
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
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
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
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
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
        if (Qt.platform.pluginName === "offscreen")
            skip("needs a window that draws with the graphics card: offscreen, the state layer is not drawn");
        const layer = createLayer({
            color: "#000000",
            hovered: true
        });
        tryVerify(() => Math.abs(redAtMiddle(layer) - 235) <= 1);
        layer.enabled = false;
        compare(redAtMiddle(layer), 255);
    }

    // The inside of a layer: its InkFeatures and the animation that is its clock. Not
    // part of the layer's interface; the test reaches them to check the cause of a frame,
    // not only the frames.
    function inkOf(layer: StateLayer): InkFeatures {
        for (const child of layer.data) {
            if (child instanceof InkFeatures)
                return child as InkFeatures;
        }
        return null;
    }

    function clockOf(layer: StateLayer): NumberAnimation {
        for (const child of layer.data) {
            if (child instanceof NumberAnimation)
                return child as NumberAnimation;
        }
        return null;
    }

    // Whether the ink has settled: it animates no more, and its clock runs no more
    function settled(ink: InkFeatures, clock: NumberAnimation): bool {
        return !ink.animating && !clock.running;
    }

    // Waits for the layer's ink to settle. A helper of its own, because a local variable
    // that an arrow function captures loses its type for qmllint, which then checks
    // nothing that is read from it.
    function waitUntilSettled(layer: StateLayer, what: string) {
        tryVerify(() => testCase.settled(testCase.inkOf(layer), testCase.clockOf(layer)), 5000, what);
    }

    // No frame while the scene rests (see test_restsWhenNothingMoves); nothing to count
    // under the software renderer
    function noFrameWhileResting(layer: StateLayer) {
        if (layer.GraphicsInfo.api === GraphicsInfo.Software)
            return;
        const view = testCase.Window.window;
        verify(view);
        frames.target = view;
        frames.clear();
        view.update();
        tryVerify(() => frames.count > 0, 5000, "the frame the test asked for");
        frames.clear();
        wait(200);
        compare(frames.count, 0, "frames while resting");
    }

    // An idle layer must not keep the window drawing: no animation runs and nothing asks
    // for a frame while nothing changes, neither before anything was shown nor while a
    // state is shown and its fade is over.
    //
    // The cause is asserted, not a time: the clock animation runs only while the ink is
    // animating, and the ink stops animating once the fade has settled. tryVerify gives
    // the settling 5 s, which a fade of 50 ms needs only when the machine is very slow.
    //
    // In a window that draws, the frames are counted as well. Not under the software
    // renderer: the layer's shader is left out there, and the frames say nothing (not
    // even a running animation makes one). Once settled, the window is made to draw one
    // frame of its own (Window.update) and the test waits for it; a frame the settling
    // had asked for is then behind it, so the frames that follow can come only from
    // something that asks for new ones. No frame may come within 200 ms. Load can delay
    // a frame but not make one, so the count cannot fail because the machine is slow;
    // under heavy load a wrong frame might come after the 200 ms and pass unseen, which
    // the cause above still catches.
    function test_restsWhenNothingMoves() {
        const layer = createLayer({
            color: "#000000"
        });
        const ink = inkOf(layer);
        const clock = clockOf(layer);
        verify(ink);
        verify(clock);

        // nothing shown: nothing runs, nothing is drawn
        verify(settled(ink, clock));
        verify(!ink.drawn);
        noFrameWhileResting(layer);

        // hovered: the fade runs, then rests with the state shown
        layer.hovered = true;
        verify(ink.animating);
        verify(clock.running);
        waitUntilSettled(layer, "the hover's fade settles");
        verify(ink.drawn);
        // the opacity in whole steps of an 8-bit alpha, as the source paints it: 20 / 255
        fuzzyCompare(ink.highlightOpacity, Math.round(StateLayers.hoverOpacity * 255) / 255, 0.0001);
        noFrameWhileResting(layer);

        // no longer hovered: the fade runs, then nothing is shown and nothing runs
        layer.hovered = false;
        verify(ink.animating);
        waitUntilSettled(layer, "the fade out settles");
        verify(!ink.drawn);
        compare(ink.highlightOpacity, 0);
        noFrameWhileResting(layer);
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
