// SPDX-License-Identifier: BSD-3-Clause

pragma ComponentBehavior: Bound
pragma Singleton
import QtQuick
import Material3

// What a ButtonContainer makes when a button first needs it, and nothing an app uses: the
// components are here once for all buttons, since a button that never changes its shape and
// is no toggle button, which is nearly every one, would carry them for nothing.
//
// What is made here lives in the context of this singleton. That of a container can end
// before the container is deleted: a Loader, a view or a Repeater ends it at once and leaves
// the deletion for later, and the clock ticks in between. The properties of the container can
// be read and written then, but it has no functions any more. So what is made here calls none
// of the container's: the functions it needs are here, and the container calls them too.
QtObject {
    id: root

    // Whether the corners of a container are its own to show (ButtonContainer.qml). A
    // function, so that a button whose shape never changes does not watch its corners.
    function ownsShape(container: ButtonContainer): bool {
        const radius = container.radius;
        return radius === container.shownRadius && container.topLeftRadius === radius && container.topRightRadius === radius && container.bottomLeftRadius === radius && container.bottomRightRadius === radius;
    }

    // Draws a radius of the shape, unless the corners are somebody else's
    function show(container: ButtonContainer, radius: real): void {
        if (!root.ownsShape(container))
            return;
        container.shownRadius = radius;
        container.radius = radius;
    }

    // What moves the shape of a container (buttonshapemotion.h). It is given the container
    // and the shape that is shown, as a corner radius, and draws through show();
    // the shape to go to is set on it after that.
    readonly property Component shapeMotion: Component {
        ButtonShapeMotion {
            id: motion

            required property ButtonContainer container

            // Rect.shortestSide of the Material (flutter: painting/stadium_border.dart:376)
            shortestSide: Math.min(motion.container.width, motion.container.height)
            // Only while it is the container's: the container destroys it where the level
            // changes and where its corners are its own again, and Qt deletes it later, so
            // the clock still moves it for a while (ButtonContainer.followShape(),
            // retakeShape()). What it is made with is the radius the container shows.
            onRadiusChanged: {
                if (motion.container.shapeMotion === motion)
                    root.show(motion.container, motion.radius);
            }
        }
    }

    // What tells assistive technology of a toggle button; it is given the container
    readonly property Component toggle: Component {
        ButtonToggle {}
    }
}
