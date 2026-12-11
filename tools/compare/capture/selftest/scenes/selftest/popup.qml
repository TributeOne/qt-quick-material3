// SPDX-License-Identifier: BSD-3-Clause

// Self-test: a popup, which lives in the window's overlay and not below the
// scene. It opens with the states "open" and "open-<ms>" and moves 100 to the
// right in 100 ms while it does.

import QtQuick
import QtQuick.Templates as T
import Material3Compare

Scene {
    id: scene

    parts: ({
            panel: surface(panel)
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    T.Popup {
        id: popup

        closePolicy: T.Popup.NoAutoClose
        height: 40
        popupType: T.Popup.Item
        visible: scene.sceneState.startsWith("open")
        width: 100
        x: 20
        y: 30

        background: Rectangle {
            id: panel

            color: "#336699"
        }
        enter: Transition {
            NumberAnimation {
                duration: 100
                from: 20
                property: "x"
                to: 120
            }
        }
    }
}
