// SPDX-License-Identifier: BSD-3-Clause

// The scenes snack_bar/*: a snack bar with the content "Supporting text",
// shown when the scene is created. A scene sets what it adds to that: the
// label of an action, the close icon or the behavior. What a scene does not
// set stays the bar's default, as in the original.
//
// The original shows the bar in a scaffold of 360 x 160 at the top of the
// scene. Here that is an item of this size, and the bar is its child, so
// the item is the bar's parent: the bar is expected to lie on the bottom
// edge of its parent, not of the window. The scene floating is 16 higher
// than the scaffold, for the shadow of the bar, which keeps its distance to
// the scaffold's bottom edge; in every other scene the scaffold is the
// scene.
//
// The part container is the bar's background, label the line of the
// content, action the painted box of the action's button and close_icon the
// square of the close icon.
//
// States: enabled is the bar shown and settled, before its display time has
// passed. open-0100 and open-0175 are time points of the entrance, counted
// from the scene's creation.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias actionLabel: bar.actionLabel
    property alias behavior: bar.behavior
    property alias showCloseIcon: bar.showCloseIcon

    parts: {
        const listed = {
            container: surface(bar.background),
            label: text(bar.labelItem)
        };
        if (bar.actionLabel.length > 0)
            listed.action = surface(bar.actionItem);
        if (bar.showCloseIcon)
            listed.close_icon = icon(bar.closeIconItem);
        return listed;
    }

    Component.onCompleted: bar.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Item {
        id: scaffold

        anchors.alignWhenCentered: false
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        height: 160
        width: 360

        SnackBar {
            id: bar

            content: "Supporting text"
        }
    }
}
