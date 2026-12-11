// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a press that lasts until the program lifts it. The press mark is
// 20 wide while the button is down and 10 wide otherwise. The click mark turns
// 20 wide for good when the button is clicked, which only a press that was
// held until its release ends in.

import QtQuick
import QtQuick.Templates as T
import Material3Compare

Scene {
    id: scene

    parts: ({
            pressMark: surface(pressMark),
            clickMark: surface(clickMark)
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

    Rectangle {
        id: clickMark

        color: "#336699"
        height: 10
        width: 10
        y: 20
    }

    T.Button {
        id: button

        anchors.centerIn: parent
        height: 40
        width: 100

        background: Rectangle {
            color: "#cccccc"
        }

        onClicked: clickMark.width = 20
    }
}
