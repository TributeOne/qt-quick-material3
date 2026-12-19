// SPDX-License-Identifier: BSD-3-Clause

// The scenes of navigation_bar: a bar of three destinations at the bottom of the scene, as wide
// as the scene, the first one chosen. The parts are the bar, its destinations, their icons and
// the lines of their labels, and the indicator of the chosen destination where the original's
// scene measures it. The states are driven on the last destination.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property int labelBehavior: NavigationBar.AlwaysShow
    property bool secondEnabled: true
    // Whether the labels are parts
    property bool labelParts: true
    // Whether the indicator is a part in the state of the moment
    property bool indicatorPart: true

    readonly property alias bar: bar

    function partsOf(destinations: list<NavigationDestination>): var {
        const all = {
            container: surface(bar)
        };
        for (let i = 0; i < destinations.length; ++i) {
            all["destination_" + i] = surface(destinations[i]);
            all["icon_" + i] = icon(destinations[i].iconItem);
            if (scene.labelParts)
                all["label_" + i] = text(destinations[i].labelItem);
        }
        if (scene.indicatorPart)
            all["indicator"] = surface(songs.indicatorItem);
        return all;
    }

    parts: scene.partsOf([songs, search, queue])
    target: queue

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    NavigationBar {
        id: bar

        anchors.bottom: parent.bottom
        width: scene.width
        labelBehavior: scene.labelBehavior

        NavigationDestination {
            id: songs

            text: "Songs"
            icon.name: "library_music"
        }

        NavigationDestination {
            id: search

            text: "Search"
            icon.name: "search"
            enabled: scene.secondEnabled
        }

        NavigationDestination {
            id: queue

            text: "Queue"
            icon.name: "queue_music"
        }
    }
}
