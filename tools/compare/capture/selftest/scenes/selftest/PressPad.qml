// SPDX-License-Identifier: BSD-3-Clause

// Self-test: where a press goes down. The part dot is 2 x 2 and has its top
// left corner where the button was last pressed; the button is 100 x 40 at
// (70, 40). The scenes press_center and press_point are this one, the second
// with a press point.

import QtQuick
import QtQuick.Templates as T
import Material3Compare

Scene {
    id: scene

    parts: ({
            dot: surface(dot)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    T.AbstractButton {
        id: button

        anchors.centerIn: parent
        height: 40
        width: 100

        background: Rectangle {
            color: "#cccccc"
        }

        Rectangle {
            id: dot

            color: "#336699"
            height: 2
            width: 2
            x: button.pressX
            y: button.pressY
        }
    }
}
