// SPDX-License-Identifier: BSD-3-Clause

// A menu bar of three menus at the top left of the scene, 16 from both edges.
//
// bar is the bar's surface, item_file, item_view and item_help its items and label_<name> their
// lines; the last one is disabled. In the state open, container is the background of the first menu
// and label_new the line of its first entry.
//
// States: enabled is the bar alone; open has the menu of the first item open, as after a press on
// it, with that item the current one and no entry of the menu. No mouse has been over it, so the
// overlay of its focus is 0.1, where the original's is the 0.08 of the mouse that has clicked it
// (MenuPanelInk.qml): 5 of 255 apart in the light theme, within the tolerance.
// Qt shows no menu bar of its own in the bar of the system with the platform the program runs on.

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property var barParts: ({
            bar: surface(bar.surfaceItem),
            item_file: surface(bar.itemAt(0)),
            label_file: text((bar.itemAt(0) as MenuBarItem)?.labelItem ?? null),
            item_view: surface(bar.itemAt(1)),
            label_view: text((bar.itemAt(1) as MenuBarItem)?.labelItem ?? null),
            item_help: surface(bar.itemAt(2)),
            label_help: text((bar.itemAt(2) as MenuBarItem)?.labelItem ?? null)
        })

    parts: scene.sceneState !== "open" ? scene.barParts : Object.assign({
        container: surface(fileMenu.background),
        label_new: text(newItem.labelItem)
    }, scene.barParts)

    Component.onCompleted: {
        if (scene.sceneState === "open")
            (bar.itemAt(0) as MenuBarItem).triggered();
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    MenuBar {
        id: bar

        x: 16
        y: 16

        Menu {
            id: fileMenu

            title: "File"

            MenuItem {
                id: newItem

                text: "New"
            }

            MenuItem {
                text: "Open"
            }
        }

        Menu {
            title: "A longer name"

            MenuItem {
                text: "Zoom"
            }
        }

        Menu {
            title: "Help"
            enabled: false
        }
    }
}
