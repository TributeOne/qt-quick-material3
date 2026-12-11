// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import QtTest
import Material3

// HoverSensor: hovered by a mouse pointer only, never under a touch, and passive: the
// control below it keeps its presses, its clicks and its own hovered.
TestCase {
    id: testCase

    // A press in a real window is given up when another application becomes active
    // meanwhile (the window loses its activation and with it the grab): a disturbance of
    // the test, not a wrong result. The state is watched from the start of each test; a
    // test that presses calls skipIfActivationLost() after the press, before what it
    // asserts about it. Offscreen the application stays active.
    property bool activationLost: false

    function init() {
        testCase.activationLost = Application.state !== Qt.ApplicationActive;
    }

    function skipIfActivationLost() {
        if (testCase.activationLost)
            skip("The application lost the activation during the press; rerun.");
    }

    function createStage(): Stage {
        const stage = createTemporaryObject(stageComponent, testCase.parent) as Stage;
        verify(stage);
        // Qt Quick hovers what lies where it last saw a pointer, and before the first
        // event of a test that is where the pointer of the desktop happens to be
        parkPointer(stage);
        return stage;
    }

    function parkPointer(stage: Item) {
        mouseMove(stage, stage.width - 2, stage.height - 2);
    }

    function test_mouseHovers() {
        const stage = createStage();
        const sensor = stage.sensor;
        verify(!sensor.hovered);
        mouseMove(stage.control, 30, 20);
        verify(sensor.hovered);
        // it leaves the control's own hovered as it is
        verify(stage.control.hovered);
        mouseMove(stage.control, 60, 30);
        verify(sensor.hovered);
        parkPointer(stage);
        verify(!sensor.hovered);
        verify(!stage.control.hovered);
    }

    // A mouse that presses still hovers, and the control gets the press and the click
    function test_mousePressPassesThrough() {
        const stage = createStage();
        clickSpy.target = stage.control;
        clickSpy.clear();
        mouseMove(stage.control, 30, 20);
        mousePress(stage.control, 30, 20);
        testCase.skipIfActivationLost();
        verify(stage.control.down);
        verify(stage.sensor.hovered);
        mouseRelease(stage.control, 30, 20);
        testCase.skipIfActivationLost();
        verify(!stage.control.down);
        compare(clickSpy.count, 1);
    }

    function test_touchDoesNotHover() {
        const stage = createStage();
        const sensor = stage.sensor;
        clickSpy.target = stage.control;
        clickSpy.clear();
        const touch = touchEvent(stage.control);
        touch.press(0, stage.control, 40, 20).commit();
        testCase.skipIfActivationLost();
        verify(stage.control.down);
        verify(stage.control.pressed);
        verify(!sensor.hovered);
        touch.move(0, stage.control, 44, 22).commit();
        verify(!sensor.hovered);
        touch.release(0, stage.control, 44, 22).commit();
        testCase.skipIfActivationLost();
        verify(!stage.control.down);
        verify(!sensor.hovered);
        compare(clickSpy.count, 1);
        // and after a frame, when Qt Quick hovers again where it last saw a pointer
        wait(50);
        verify(!sensor.hovered);
    }

    // A mouse rests over the control while a finger goes down on it: no hover while the
    // finger is down
    function test_touchWhileTheMouseRests() {
        const stage = createStage();
        const sensor = stage.sensor;
        clickSpy.target = stage.control;
        clickSpy.clear();
        mouseMove(stage.control, 30, 20);
        verify(sensor.hovered);
        const touch = touchEvent(stage.control);
        touch.press(0, stage.control, 60, 30).commit();
        testCase.skipIfActivationLost();
        verify(stage.control.down);
        verify(!sensor.hovered);
        wait(50);
        verify(!sensor.hovered);
        touch.release(0, stage.control, 60, 30).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
        // the mouse that is moved over the control hovers again
        mouseMove(stage.control, 32, 20);
        verify(sensor.hovered);
    }

    // A touch on a child of the control that takes it is seen as well
    function test_touchOnAChild() {
        const stage = createStage();
        const sensor = stage.sensor;
        clickSpy.target = stage.inner;
        clickSpy.clear();
        mouseMove(stage.control, 30, 20);
        verify(sensor.hovered);
        const touch = touchEvent(stage.inner);
        touch.press(0, stage.inner, 20, 30).commit();
        testCase.skipIfActivationLost();
        verify(stage.inner.down);
        verify(!sensor.hovered);
        touch.release(0, stage.inner, 20, 30).commit();
        testCase.skipIfActivationLost();
        compare(clickSpy.count, 1);
    }

    function test_disabled() {
        const stage = createStage();
        const sensor = stage.sensor;
        mouseMove(stage.control, 30, 20);
        verify(sensor.hovered);
        stage.control.enabled = false;
        verify(!sensor.hovered);
        mouseMove(stage.control, 34, 22);
        verify(!sensor.hovered);
        stage.control.enabled = true;
        mouseMove(stage.control, 36, 22);
        verify(sensor.hovered);
    }

    // The sensor itself can be switched off
    function test_sensorDisabled() {
        const stage = createStage();
        const sensor = stage.sensor;
        mouseMove(stage.control, 30, 20);
        verify(sensor.hovered);
        sensor.enabled = false;
        verify(!sensor.hovered);
        verify(stage.control.hovered);
    }

    name: "HoverSensor"
    when: windowShown
    width: 200
    height: 120

    component Stage: Item {
        readonly property T.AbstractButton control: button
        readonly property HoverSensor sensor: hoverSensor
        readonly property T.AbstractButton inner: innerButton

        width: 200
        height: 120

        T.AbstractButton {
            id: button

            x: 10
            y: 10
            width: 120
            height: 60
            hoverEnabled: true

            HoverSensor {
                id: hoverSensor

                anchors.fill: parent
            }

            // a child that takes presses, declared after the sensor
            T.AbstractButton {
                id: innerButton

                x: 80
                width: 40
                height: 60
            }
        }
    }

    Component {
        id: stageComponent

        Stage {}
    }

    SignalSpy {
        id: clickSpy

        signalName: "clicked"
    }

    Connections {
        function onStateChanged() {
            if (Application.state !== Qt.ApplicationActive)
                testCase.activationLost = true;
        }

        target: Application
    }
}
