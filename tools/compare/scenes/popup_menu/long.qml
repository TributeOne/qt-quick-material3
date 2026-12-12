// SPDX-License-Identifier: BSD-3-Clause

// A popup menu button with its default icon 16 from the left edge and 200 from
// the top of a scene of 240 x 400, and its menu of twelve entries: higher than
// the room below the button, so that the menu begins at the button, grows
// downwards and is pushed up once its height no longer fits below. Opened, it
// is as high as the scene less the margins, 384, and scrolls.
//
// The part button is the button, container the background of the menu,
// label_<i> the line of the entry itemAt(i), listed where it lies wholly
// inside the scene and the surface, as the original measures it: label_0 at
// open-0050, label_0 to label_2 at open-0100, label_0 to label_3 at
// open-0150, label_0 to label_5 at open-0200, label_0 to label_6 at
// open-0250 and label_0 to label_7 in the settled open.
//
// States: the scene opens the menu when it is created. open-0050 to open-0250
// are time points of the opening, open the settled menu.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    // How many lines lie wholly inside the scene and the surface
    readonly property int labelsInView: {
        switch (scene.sceneState) {
        case "open-0050":
            return 1;
        case "open-0100":
            return 3;
        case "open-0150":
            return 4;
        case "open-0200":
            return 6;
        case "open-0250":
            return 7;
        default:
            return 8;
        }
    }

    parts: {
        const measured = {
            button: surface(button.background),
            container: surface(button.menu.background)
        };
        // The Repeater makes the entries after the scene's first evaluation of its parts:
        // the count brings this up again once they are there
        const count = Math.min(scene.labelsInView, button.menu.count);
        for (let i = 0; i < count; ++i) {
            const entry = button.menu.itemAt(i) as MenuItem;
            if (entry)
                measured["label_" + i] = text(entry.labelItem);
        }
        return measured;
    }

    Component.onCompleted: button.showButtonMenu()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    PopupMenuButton {
        id: button

        x: 16
        y: 200

        Repeater {
            model: 12

            MenuItem {
                required property int index

                text: "Item " + (index + 1)
            }
        }
    }
}
