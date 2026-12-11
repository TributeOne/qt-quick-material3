// SPDX-License-Identifier: BSD-3-Clause

// Self-test: an Animator follows the same clock. A press moves the bar to the
// right in 300 ms; the item's x stays 0 until the end, only the picture shows
// where the bar is.

import QtQuick
import Material3Compare

Scene {
    id: scene

    target: pad

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: bar

        color: "#336699"
        height: 20
        width: 20
    }

    XAnimator {
        id: right

        duration: 300
        from: 0
        target: bar
        to: 200
    }

    Item {
        id: pad

        anchors.centerIn: parent
        height: 40
        width: 100

        TapHandler {
            onPressedChanged: {
                if (pressed)
                    right.start();
            }
        }
    }
}
