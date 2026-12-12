// SPDX-License-Identifier: BSD-3-Clause

// A modal bottom sheet with its drag handle and three list tiles, "Add to
// queue", "Add to playlist" and "Share", each with an icon before its title,
// opened when the scene is created. The original is shown with
// showModalBottomSheet(showDragHandle: true) in a scene of 360 x 480; its
// route covers the scene, so the sheet lies on the scene's bottom edge.
//
// The part container is the sheet's background, drag_handle the bar of the
// handle (32 x 4), label_0 to label_2 the lines of the three titles and
// icon_0 to icon_2 their icons. The scrim is in the picture only.
//
// States: enabled is the settled sheet. open-0050, open-0100 and open-0200
// are time points of the opening, counted from the scene's creation: the
// container, and the titles and icons of the rows that are wholly inside the
// scene by then (row 0 from open-0050, row 1 from open-0100, row 2 at
// open-0200), as the original measures them; the drag handle is measured
// settled only.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // How many rows have their title and icon wholly inside the scene
    readonly property int rowsInView: scene.sceneState === "open-0050" ? 1 : scene.sceneState === "open-0100" ? 2 : 3

    parts: {
        const measured = {
            container: surface(sheet.background)
        };
        if (scene.sceneState === "enabled")
            measured.drag_handle = surface(sheet.dragHandleItem);
        const tiles = [tile0, tile1, tile2];
        for (let i = 0; i < scene.rowsInView; ++i) {
            measured["label_" + i] = text(tiles[i].titleItem);
            measured["icon_" + i] = icon(tiles[i].leading);
        }
        return measured;
    }

    Component.onCompleted: sheet.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    BottomSheet {
        id: sheet

        showDragHandle: true

        Column {
            width: sheet.availableWidth

            ListTile {
                id: tile0

                width: parent.width
                title: "Add to queue"

                leading: Icon {
                    name: "queue_music"
                }
            }

            ListTile {
                id: tile1

                width: parent.width
                title: "Add to playlist"

                leading: Icon {
                    name: "playlist_add"
                }
            }

            ListTile {
                id: tile2

                width: parent.width
                title: "Share"

                leading: Icon {
                    name: "share"
                }
            }
        }
    }
}
