// SPDX-License-Identifier: BSD-3-Clause

// The series floating_toolbar/toolbar_expand, toolbar_collapse and toolbar_expand_rtl: the
// style's HorizontalFloatingToolbar in the middle of the upper 80 of a white box and, unless
// the scene is mirrored, its VerticalFloatingToolbar in the middle of the 200 below, as on
// the original's side (FloatingToolbarScenes.kt, toolbarScene). Each has a content of one
// item without a block, and a leading and a trailing content of one item with a block.
//
// What is followed: the container of each toolbar, in its marker color, and the two blocks,
// each as far as the box of its content shows it. A block lies 12 inside its item, so where
// it is seen says at which side of its box the content stands.
//
// The colors are those of the original's side: a block differs from its container in one
// channel only, so that no mix of the two comes close to a third marker.
//
// expand: whether the trigger expands the toolbars; it collapses them otherwise.
// rtl: the horizontal toolbar alone, in a layout from right to left.
//
// Not compared by these scenes: the colors, the vibrant colors, a toolbar with more than one
// item in a content, where the item of the content in the middle stands, which has no block,
// and what the round shape of a toolbar cuts in the original and not in the style, which
// nothing reaches here.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property bool expand: true
    readonly property bool expanded: scene.expand === scene.triggered
    property bool rtl: false

    markers: scene.rtl ? {
        horizontal: "#0000FF",
        horizontal_leading: "#FF00FF",
        horizontal_trailing: "#00FFFF"
    } : {
        horizontal: "#0000FF",
        horizontal_leading: "#FF00FF",
        horizontal_trailing: "#00FFFF",
        vertical: "#FF0000",
        vertical_leading: "#FFFF00",
        vertical_trailing: "#000000"
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Item {
        height: 80
        width: 240

        HorizontalFloatingToolbar {
            LayoutMirroring.childrenInherit: true
            LayoutMirroring.enabled: scene.rtl
            anchors.alignWhenCentered: false
            anchors.centerIn: parent
            expanded: scene.expanded
            toolbarContainerColor: "#0000FF"

            leadingContent: [
                ToolbarItem {
                    blockColor: "#FF00FF"
                }
            ]
            trailingContent: [
                ToolbarItem {
                    blockColor: "#00FFFF"
                }
            ]

            ToolbarItem {}
        }
    }

    Item {
        height: 200
        visible: !scene.rtl
        width: 240
        y: 80

        VerticalFloatingToolbar {
            anchors.alignWhenCentered: false
            anchors.centerIn: parent
            expanded: scene.expanded
            toolbarContainerColor: "#FF0000"

            leadingContent: [
                ToolbarItem {
                    blockColor: "#FFFF00"
                }
            ]
            trailingContent: [
                ToolbarItem {
                    blockColor: "#000000"
                }
            ]

            ToolbarItem {}
        }
    }
}
