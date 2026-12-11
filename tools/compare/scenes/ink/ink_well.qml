// SPDX-License-Identifier: BSD-3-Clause

// A state layer on a plain surface: hovered, focused, and the ripple of a
// press while it is held and after it is lifted. The surface with its state
// layer is the background of a bare button, wired as a control of the style
// wires it. The part container is the surface.

import QtQuick
import QtQuick.Templates as T
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(container)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    T.AbstractButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        height: 56
        hoverEnabled: true
        width: 160

        background: Rectangle {
            id: container

            color: button.Theme.colorScheme.surfaceContainer

            StateLayer {
                anchors.fill: parent
                color: button.Theme.colorScheme.onSurface
                focused: button.visualFocus
                hovered: button.hovered
                pressX: button.pressX
                pressY: button.pressY
                pressed: button.down
            }
        }
    }
}
