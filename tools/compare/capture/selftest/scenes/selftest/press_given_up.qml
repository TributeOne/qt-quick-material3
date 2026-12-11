// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a scene that gives up the press itself, 100 ms after it went
// down: the button is disabled under the finger, which takes the touch away
// from it as a press is taken away from outside. The press mark is 20 wide
// while the button is down and 10 wide otherwise.

import QtQuick
import QtQuick.Templates as T
import Material3Compare

Scene {
    id: scene

    parts: ({
            pressMark: surface(pressMark)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: pressMark

        color: "#336699"
        height: 10
        width: button.down ? 20 : 10
    }

    Timer {
        interval: 100
        running: button.down

        onTriggered: button.enabled = false
    }

    T.Button {
        id: button

        anchors.centerIn: parent
        height: 40
        width: 100

        background: Rectangle {
            color: "#cccccc"
        }
    }
}
