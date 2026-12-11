// SPDX-License-Identifier: BSD-3-Clause

// Self-test: hover and press with pointer handlers. A mark is 20 wide while
// its condition holds and 10 wide otherwise. The first HoverHandler is hovered
// by a mouse only; the second by any pointer, a finger on a touch screen
// included.

import QtQuick
import Material3Compare

Scene {
    id: scene

    parts: ({
            hoverMark: surface(hoverMark),
            anyHoverMark: surface(anyHoverMark),
            pressMark: surface(pressMark)
        })
    target: pad

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: hoverMark

        color: "#336699"
        height: 10
        width: mouseHover.hovered ? 20 : 10
    }

    Rectangle {
        id: anyHoverMark

        color: "#336699"
        height: 10
        width: anyHover.hovered ? 20 : 10
        y: 20
    }

    Rectangle {
        id: pressMark

        color: "#336699"
        height: 10
        width: tap.pressed ? 20 : 10
        y: 40
    }

    Rectangle {
        id: pad

        anchors.centerIn: parent
        color: "#cccccc"
        height: 40
        width: 100

        HoverHandler {
            id: mouseHover

            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        }

        HoverHandler {
            id: anyHover
        }

        TapHandler {
            id: tap
        }
    }
}
