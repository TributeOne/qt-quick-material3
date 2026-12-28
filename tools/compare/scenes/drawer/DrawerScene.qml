// SPDX-License-Identifier: BSD-3-Clause

// The scenes of drawer: a drawer at one side with three list tiles, "Songs", "Albums" and
// "Artists", each with an icon before its title, opened when the scene is created.
//
// The part container is the drawer's background, label_0 to label_2 the lines of the titles
// and icon_0 to icon_2 their icons, settled and at open-0200, as the original measures them.
// The scrim is in the picture only.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property int alignment: Drawer.Start

    parts: {
        const measured = {
            container: surface(drawer.background)
        };
        if (scene.sceneState === "enabled" || scene.sceneState === "open-0200") {
            const tiles = [tile0, tile1, tile2];
            for (let i = 0; i < tiles.length; ++i) {
                measured["label_" + i] = text(tiles[i].titleItem);
                measured["icon_" + i] = icon(tiles[i].leading);
            }
        }
        return measured;
    }

    Component.onCompleted: drawer.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Drawer {
        id: drawer

        alignment: scene.alignment

        Column {
            width: drawer.availableWidth

            ListTile {
                id: tile0

                width: parent.width
                title: "Songs"

                leading: Icon {
                    name: "library_music"
                }
            }

            ListTile {
                id: tile1

                width: parent.width
                title: "Albums"

                leading: Icon {
                    name: "album"
                }
            }

            ListTile {
                id: tile2

                width: parent.width
                title: "Artists"

                leading: Icon {
                    name: "person"
                }
            }
        }
    }
}
