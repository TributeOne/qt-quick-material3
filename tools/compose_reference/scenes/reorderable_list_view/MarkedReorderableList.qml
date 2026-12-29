// SPDX-License-Identifier: BSD-3-Clause

// The series reorderable_list_view/*: a ReorderableListView of one row in the middle of a
// white box, whose row is picked up or let go in its place. The original has no such list; what
// is compared is what lies behind the dragged row, which is the container of its dragged
// ListItem (ReorderableListViewScenes.kt).
//
// Followed is the shape of that container: it has the marker color in every state and is
// covered but for a slit at its end, whose height says how round the two corners there are
// (shared/CornerSlit.qml). The row itself draws nothing while it is dragged. While it is not,
// there is no container behind it, and it draws one in its place, the one the original's item has
// all the time.
//
// The corners go from 0 to 16 in the part, and from 4 to 16 here, by the part's own spring: the
// original throws when that takes them below 0 (foundation: CornerBasedShape.kt:125), and has 4 at
// rest in its scene. The part's stop at 0 (ReorderableListProxy.qml).
//
// The shadow is not shown, as on the original's side, whose elevation is 0 there: it lies on the
// white around the corners. Not covered: the elevation, and the color of the container, which is
// one color here; both come from the same two springs as the shape or from one of their own
// (tests/auto/reorderablelistview).
//
// lifted: whether the row is held already before the trigger, which then lets it go; the trigger
// picks it up otherwise.

pragma ComponentBehavior: Bound

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    property bool lifted: false
    readonly property real rest: 4
    readonly property ReorderableListProxy proxy: list.proxyItem as ReorderableListProxy

    markers: ({
            corner: "#FF00FF"
        })

    Component.onCompleted: {
        list.forceLayout();
        if (scene.lifted)
            list.reorderArea.dragBy(0, Qt.point(0, 0));
    }

    onTriggeredChanged: {
        if (scene.lifted)
            list.reorderArea.letGo();
        else
            list.reorderArea.dragBy(0, Qt.point(0, 0));
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    ReorderableListView {
        id: list

        anchors.centerIn: parent
        buildDefaultDragHandles: false
        height: 56
        model: 1
        width: 200

        delegate: Item {
            height: 56
            width: 200

            Rectangle {
                anchors.fill: parent
                color: "#FF00FF"
                radius: scene.rest
                visible: !list.reordering

                CornerSlit {}
            }
        }
    }

    CornerSlit {
        parent: scene.proxy?.background ?? scene
        visible: scene.proxy !== null
    }

    Binding {
        property: "color"
        target: scene.proxy?.background ?? null
        value: "#FF00FF"
        when: scene.proxy !== null
    }

    Binding {
        property: "radius"
        target: scene.proxy?.background ?? null
        value: scene.rest + (Shapes.large - scene.rest) * (scene.proxy?.motion.shapeShare ?? 0)
        when: scene.proxy !== null
    }

    Binding {
        property: "visible"
        target: scene.proxy?.shadowItem ?? null
        value: false
        when: scene.proxy !== null
    }
}
