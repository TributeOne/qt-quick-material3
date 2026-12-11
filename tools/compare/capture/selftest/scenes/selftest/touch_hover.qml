// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a touch hovers nothing, also while the scene is animated. The
// hover mark turns 20 wide for good as soon as the button or the handler has
// been hovered once.

import QtQuick
import QtQuick.Templates as T
import Material3Compare

Scene {
    id: scene

    property bool everHovered: button.hovered || hover.hovered

    parts: ({
            hoverMark: surface(hoverMark),
            pressMark: surface(pressMark)
        })
    target: button

    onEverHoveredChanged: {
        if (everHovered)
            hoverMark.width = 20;
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: hoverMark

        color: "#336699"
        height: 10
        width: 10
    }

    Rectangle {
        id: pressMark

        color: "#336699"
        height: 10
        width: button.down ? 20 : 10
        y: 20
    }

    Rectangle {
        color: "#336699"
        height: 10
        width: 10
        y: 100

        NumberAnimation on x {
            duration: 1000
            from: 0
            loops: Animation.Infinite
            to: 200
        }
    }

    T.Button {
        id: button

        anchors.centerIn: parent
        height: 40
        hoverEnabled: true
        width: 100

        background: Rectangle {
            color: "#cccccc"
        }

        HoverHandler {
            id: hover

            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        }
    }
}
