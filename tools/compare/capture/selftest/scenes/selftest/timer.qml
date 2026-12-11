// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a Timer follows the same clock. The flag widens 100 ms after the
// press.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            flag: surface(flag)
        })
    target: pad

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: flag

        color: "#336699"
        height: 20
        width: 10
    }

    Timer {
        id: timer

        interval: 100

        onTriggered: flag.width = 20
    }

    Item {
        id: pad

        anchors.centerIn: parent
        height: 40
        width: 100

        TapHandler {
            onPressedChanged: {
                if (pressed)
                    timer.start();
            }
        }
    }
}
