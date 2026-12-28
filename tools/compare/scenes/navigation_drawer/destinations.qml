// SPDX-License-Identifier: BSD-3-Clause

// The destinations of a navigation drawer, with a headline before them, a divider and a fourth
// one, disabled, on the drawer's surface at the left of the scene. The original's drawer is a
// widget and stands there by itself; the style's is a popup, which would still be on its way in
// when a state begins with the scene, so what a drawer does for its destinations is written out
// here. The states are driven on the second destination, which is not chosen; a tap chooses it.
//
// The part container is the surface, headline the text, tile_0 to tile_3 the destinations,
// icon_ and label_ their icons and labels, and indicator the one of the first destination while
// it is chosen. In the states released- the indicators are on their way and are compared by
// their pixels.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property int chosen: 0

    parts: {
        const measured = {
            container: surface(drawer),
            headline: text(headline)
        };
        const destinations = [songs, search, queue, settings];
        for (let i = 0; i < destinations.length; ++i) {
            measured["tile_" + i] = surface(destinations[i]);
            measured["icon_" + i] = icon(destinations[i].iconItem);
            measured["label_" + i] = text(destinations[i].labelItem);
        }
        if (!scene.sceneState.startsWith("released-"))
            measured.indicator = surface(songs.indicatorItem);
        return measured;
    }
    target: search

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Rectangle {
        id: drawer

        width: 304
        height: parent.height
        topRightRadius: 16
        bottomRightRadius: 16
        color: drawer.Theme.colorScheme.surfaceContainerLow
    }

    Column {
        width: drawer.width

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

            selected: scene.chosen === 0
            text: "Songs"
            icon.name: "library_music"
        }

        NavigationDrawerDestination {
            id: search

            selected: scene.chosen === 1
            text: "Search"
            onClicked: scene.chosen = 1
            icon.name: "search"
        }

        NavigationDrawerDestination {
            id: queue

            selected: scene.chosen === 2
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

            selected: scene.chosen === 3
            text: "Settings"
            icon.name: "settings"
            enabled: false
        }
    }
}
