// SPDX-License-Identifier: BSD-3-Clause

// A standard bottom sheet over the whole scene, 360 x 560, with a
// DraggableScrollableSheet without expand in it that holds three list tiles,
// "Add to queue", "Add to playlist" and "Share", each with an icon before its
// title. The original is the bottomSheet of a Scaffold.
//
// The part container is the sheet's background, label_0 to label_2 the lines
// of the three titles and icon_0 to icon_2 their icons.
//
// States: low is the sheet at the size 0.1, 56 high, in which only the first
// row is measured; high is the sheet at 0.7, 392 high, with the three rows.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property bool high: scene.sceneState === "high"

    parts: {
        const measured = {
            container: surface(sheet.background)
        };
        const tiles = [tile0, tile1, tile2];
        for (let i = 0; i < (scene.high ? 3 : 1); ++i) {
            measured["label_" + i] = text(tiles[i].titleItem);
            measured["icon_" + i] = icon(tiles[i].leading);
        }
        return measured;
    }

    StandardBottomSheet {
        id: sheet

        anchors.fill: parent

        DraggableScrollableSheet {
            id: draggable

            expand: false
            initialChildSize: scene.high ? 0.7 : 0.1
            minChildSize: 0.1

            // the rows from the top, cut where the sheet ends, as the original's list is
            Item {
                width: draggable.availableWidth
                height: draggable.availableHeight
                clip: true

                Column {
                    width: parent.width

                    ListTile {
                        id: tile0

                        width: parent.width
                        title: "Add to queue"
                        interactive: false

                        leading: Icon {
                            name: "queue_music"
                        }
                    }

                    ListTile {
                        id: tile1

                        width: parent.width
                        title: "Add to playlist"
                        interactive: false

                        leading: Icon {
                            name: "playlist_add"
                        }
                    }

                    ListTile {
                        id: tile2

                        width: parent.width
                        title: "Share"
                        interactive: false

                        leading: Icon {
                            name: "share"
                        }
                    }
                }
            }
        }
    }
}
