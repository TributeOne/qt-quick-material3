// SPDX-License-Identifier: BSD-3-Clause

// The scenes of navigation_rail: a rail of three destinations at the left of the scene, as high
// as the scene, the first one chosen. The parts are the rail, its destinations, their icons and
// the lines of their labels, and the indicator of the chosen destination where the original's
// scene measures it. The states are driven on the last destination.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property int labelType: NavigationRail.None
    property bool extended: false
    // Whether a tap on the leading box extends the rail
    property bool extendsOnTap: false
    property bool secondEnabled: true
    property bool useIndicator: true
    // leading and trailing, with the group in the middle
    property bool slots: false
    property real elevation: 0
    property bool mirrored: false
    // Whether the labels are parts
    property bool labelParts: true
    // Whether the indicator is a part in the state of the moment
    property bool indicatorPart: true

    readonly property alias rail: rail

    function partsOf(destinations: list<NavigationRailDestination>): var {
        const all = {
            container: surface(rail)
        };
        for (let i = 0; i < destinations.length; ++i) {
            all["destination_" + i] = surface(destinations[i]);
            all["icon_" + i] = icon(destinations[i].iconItem);
            if (scene.labelParts)
                all["label_" + i] = text(destinations[i].labelItem);
        }
        if (scene.indicatorPart)
            all["indicator"] = surface(songs.indicatorItem);
        if (scene.slots || scene.extendsOnTap)
            all["leading"] = surface(leadingBox);
        if (scene.slots)
            all["trailing"] = surface(trailingBox);
        return all;
    }

    parts: scene.partsOf([songs, search, queue])
    target: scene.extendsOnTap ? leadingBox : queue

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    NavigationRail {
        id: rail

        x: scene.mirrored ? scene.width - rail.width : 0
        height: scene.height
        labelType: scene.labelType
        extended: scene.extended
        useIndicator: scene.useIndicator
        elevation: scene.elevation
        groupAlignment: scene.slots ? 0 : -1
        trailingAtBottom: scene.slots
        leading: scene.slots || scene.extendsOnTap ? leadingBox : null
        trailing: scene.slots ? trailingBox : null
        LayoutMirroring.enabled: scene.mirrored
        LayoutMirroring.childrenInherit: true

        NavigationRailDestination {
            id: songs

            text: "Songs"
            icon.name: "library_music"
        }

        NavigationRailDestination {
            id: search

            text: "Search"
            icon.name: "search"
            enabled: scene.secondEnabled
        }

        NavigationRailDestination {
            id: queue

            text: "Queue"
            icon.name: "queue_music"
        }
    }

    Rectangle {
        id: leadingBox

        width: 56
        height: 40
        visible: rail.leading !== null
        color: scene.Theme.colorScheme.tertiaryContainer

        // no TapHandler: it takes a press for a long one by the wall clock, which goes on while the
        // capture's animation time stands
        MouseArea {
            anchors.fill: parent
            onClicked: rail.extended = true
        }
    }

    Rectangle {
        id: trailingBox

        width: 40
        height: 24
        visible: rail.trailing !== null
        color: scene.Theme.colorScheme.tertiaryContainer
    }
}
