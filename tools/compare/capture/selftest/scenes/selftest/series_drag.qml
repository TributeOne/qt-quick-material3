// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a series with a gesture. The bar, 20 x 20, has its centre where
// the finger is, and stays where the finger left it; the lift moves it to the
// right by 100 in 300 ms. What the scene saw of the gesture is drawn too:
// - an orange mark of 4 x 4 around the place the finger went down at,
// - a red mark of 4 x 4 around every place the finger was reported at after,
// - the green line at the bottom, 1 long for every 2 ms of animation time
//   that passed while the finger was down,
// - the purple line above it, 1 long for every 10 pixels a second of the
//   finger's velocity downwards as Qt tells it at the lift,
// - the dark blue line above that, 2 long for every step in which that
//   animation time passed.

import QtQuick
import Material3Compare

Scene {
    id: scene

    // where the finger was seen last, the bar's centre
    property point place: Qt.point(10, 10)
    property point pressPlace: Qt.point(-10, -10)
    property bool lifted: false
    property real liftVelocity: 0
    property int steps: 0

    markers: ({
            bar: "#336699"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    ListModel {
        id: trail
    }

    Repeater {
        model: trail

        Rectangle {
            required property real placeX
            required property real placeY

            color: "#cc0000"
            height: 4
            width: 4
            x: placeX - 2
            y: placeY - 2
        }
    }

    Rectangle {
        color: "#ff9900"
        height: 4
        width: 4
        x: scene.pressPlace.x - 2
        y: scene.pressPlace.y - 2
    }

    Rectangle {
        id: bar

        property real slide: 0

        color: scene.markers.bar
        height: 20
        width: 20
        x: scene.place.x - 10 + bar.slide
        y: scene.place.y - 10
    }

    Rectangle {
        id: clock

        color: "#00aa00"
        height: 4
        y: scene.height - 4

        onWidthChanged: ++scene.steps
    }

    Rectangle {
        color: "#0000aa"
        height: 4
        width: 2 * scene.steps
        y: scene.height - 12
    }

    Rectangle {
        color: "#aa00aa"
        height: 4
        width: scene.liftVelocity / 10
        y: scene.height - 8
    }

    NumberAnimation {
        duration: 1000
        from: 0
        property: "width"
        running: finger.active
        target: clock
        to: 500
    }

    NumberAnimation {
        duration: 300
        from: 0
        property: "slide"
        running: scene.lifted
        target: bar
        to: 100
    }

    DragHandler {
        id: finger

        acceptedDevices: PointerDevice.TouchScreen
        dragThreshold: 0
        target: null

        // The move with which the drag begins changes the centroid before the handler is
        // active: the place is taken at both
        function see() {
            scene.place = finger.centroid.position;
            trail.append({
                    placeX: scene.place.x,
                    placeY: scene.place.y
                });
        }

        onActiveChanged: {
            if (finger.active) {
                scene.pressPlace = finger.centroid.pressPosition;
                finger.see();
                return;
            }
            scene.liftVelocity = finger.centroid.velocity.y;
            scene.lifted = true;
        }
        onCentroidChanged: {
            if (finger.active)
                finger.see();
        }
    }
}
