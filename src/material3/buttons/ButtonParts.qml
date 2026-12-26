// SPDX-License-Identifier: BSD-3-Clause

pragma ComponentBehavior: Bound
pragma Singleton
import QtQuick
import Material3

// What a ButtonContainer makes when a button first needs it, and nothing an app uses: the
// components are here once for all buttons, since a button that never changes its shape and
// is no toggle button, which is nearly every one, would carry them for nothing.
QtObject {
    // What moves the shape of a container (buttonshapemotion.h). It is given the container
    // and the shape that is shown, as a corner radius, and draws through the container's
    // show(); the shape to go to is set on it after that.
    readonly property Component shapeMotion: Component {
        ButtonShapeMotion {
            id: motion

            required property ButtonContainer container

            // Rect.shortestSide of the Material (flutter: painting/stadium_border.dart:376)
            shortestSide: Math.min(motion.container.width, motion.container.height)
            onRadiusChanged: motion.container.show(motion.radius)
        }
    }

    // What tells assistive technology of a toggle button; it is given the container
    readonly property Component toggle: Component {
        ButtonToggle {}
    }
}
