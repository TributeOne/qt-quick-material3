// SPDX-License-Identifier: BSD-3-Clause

// An expansion tile as the last of three rows in a card, closed and, in the state expanded,
// open with two dense list tiles: its two lines reach over the card's whole surface. The part
// card is the card's surface, container the tile, the others as in expansion_tile/open.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property bool expanded: scene.sceneState === "expanded"
    readonly property Item rows: tile.bodyItem?.children[0] ?? null

    parts: {
        const parts = {
            card: surface(card.background),
            container: surface(tile),
            header: surface(tile.headerItem),
            title: text(tile.headerItem.titleItem),
            first: text(first.titleItem),
            choice: text(choice.titleItem)
        };
        if (scene.rows !== null) {
            parts["row_0"] = text((scene.rows.children[0] as ListTile).titleItem);
            parts["row_1"] = text((scene.rows.children[1] as ListTile).titleItem);
        }
        return parts;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Card {
        id: card

        width: parent.width

        Column {
            width: parent.width

            ListTile {
                id: first

                title: "First"
                width: parent.width
            }

            RadioListTile {
                id: choice

                checked: true
                title: "Choice"
                width: parent.width
            }

            ExpansionTile {
                id: tile

                expanded: scene.expanded
                title: "Title"
                width: parent.width

                content: Column {
                    ListTile {
                        dense: true
                        title: "One"
                        width: parent.width
                    }

                    ListTile {
                        dense: true
                        title: "Two"
                        width: parent.width
                    }
                }
                leading: Icon {
                    name: "bookmark_border"
                }
            }
        }
    }
}
