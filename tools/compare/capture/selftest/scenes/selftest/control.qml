// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a control's focus, hover and press. A mark is 20 wide while its
// condition holds and 10 wide otherwise; the focus mark is 15 wide while the
// button has active focus without showing it.

import QtQuick
import QtQuick.Templates as T
import Material3Compare

Scene {
    id: scene

    parts: ({
            focusMark: surface(focusMark),
            hoverMark: surface(hoverMark),
            pressMark: surface(pressMark)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Rectangle {
        id: focusMark

        color: "#336699"
        height: 10
        width: button.visualFocus ? 20 : button.activeFocus ? 15 : 10
    }

    Rectangle {
        id: hoverMark

        color: "#336699"
        height: 10
        width: button.hovered ? 20 : 10
        y: 20
    }

    Rectangle {
        id: pressMark

        color: "#336699"
        height: 10
        width: button.down ? 20 : 10
        y: 40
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
    }
}
