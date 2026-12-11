// SPDX-License-Identifier: BSD-3-Clause

// Self-test: animation time. A press moves the bar to the right in 300 ms,
// the release moves it down in 200 ms, both linearly.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            bar: surface(bar)
        })
    target: area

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

    NumberAnimation {
        id: right

        duration: 300
        from: 0
        property: "x"
        target: bar
        to: 200
    }

    NumberAnimation {
        id: down

        duration: 200
        from: 0
        property: "y"
        target: bar
        to: 100
    }

    MouseArea {
        id: area

        anchors.centerIn: parent
        height: 40
        width: 100

        onPressed: right.start()
        onReleased: down.start()
    }
}
