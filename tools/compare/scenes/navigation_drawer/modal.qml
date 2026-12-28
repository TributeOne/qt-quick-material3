// SPDX-License-Identifier: BSD-3-Clause

// A navigation drawer with a headline, three destinations, a divider and a fourth destination,
// disabled, opened when the scene is created, settled over its scrim.
//
// The part container is the drawer's background, headline the text, tile_0 to tile_3 the
// destinations, icon_ and label_ their icons and labels, and indicator the one of the first
// destination, which is chosen.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: {
        const measured = {
            container: surface(drawer.background),
            headline: text(headline)
        };
        const destinations = [songs, search, queue, settings];
        for (let i = 0; i < destinations.length; ++i) {
            measured["tile_" + i] = surface(destinations[i]);
            measured["icon_" + i] = icon(destinations[i].iconItem);
            measured["label_" + i] = text(destinations[i].labelItem);
        }
        measured.indicator = surface(songs.indicatorItem);
        return measured;
    }

    Component.onCompleted: drawer.open()

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    NavigationDrawer {
        id: drawer

        Item {
            width: parent.width
            height: 16 + headline.height + 10

            Label {
                id: headline

                x: 28
                y: 16
                width: parent.width - 28 - 16 // the list stretches it
                font: headline.Theme.textTheme.titleSmall.font
                lineHeightMode: Text.FixedHeight
                lineHeight: headline.Theme.textTheme.titleSmall.pixelLineHeight
                height: headline.lineHeight
                topPadding: TextLeading.topPadding(headline.font, headline.lineHeight, Text.AlignTop)
                bottomPadding: TextLeading.bottomPadding(headline.font, headline.lineHeight, Text.AlignTop)
                text: "Library"
            }
        }

        NavigationDrawerDestination {
            id: songs

            text: "Songs"
            icon.name: "library_music"
        }

        NavigationDrawerDestination {
            id: search

            text: "Search"
            icon.name: "search"
        }

        NavigationDrawerDestination {
            id: queue

            text: "Queue"
            icon.name: "queue_music"
        }

        Divider {
            width: parent.width
            indent: 28
            endIndent: 28
        }

        NavigationDrawerDestination {
            id: settings

            text: "Settings"
            icon.name: "settings"
            enabled: false
        }
    }
}
