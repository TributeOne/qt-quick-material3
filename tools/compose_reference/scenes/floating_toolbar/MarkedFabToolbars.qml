// SPDX-License-Identifier: BSD-3-Clause

// The series floating_toolbar/toolbar_fab_*: the style's HorizontalFloatingToolbar beside a
// FloatingToolbarFloatingActionButton in the middle of the upper 96 of a white box and,
// unless the scene is mirrored, its VerticalFloatingToolbar beside one in the middle of the
// 184 below, as on the original's side (FloatingToolbarScenes.kt, fabToolbarScene). The
// content of each is two items, the first with a block; the button has no icon.
//
// What is followed: the toolbar, which is the style's background, in its marker color; the
// button, in its; and the block of the first item, as far as the toolbar shows it.
//
// The shadows are the style's, as the original's side keeps the original's: over white a
// shadow is far from every marker.
//
// expand: whether the trigger expands the toolbars; it collapses them otherwise.
// startTop: the buttons are at the start and at the top. Otherwise the scene sets no
// position, and they are where the style's default puts them: at the end and at the bottom,
// as on the original's side.
// rtl: the horizontal toolbar alone, in a layout from right to left.
//
// Not compared by these scenes: the colors, the shadows, the button's corners and its icon.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property bool expand: true
    readonly property bool expanded: scene.expand === scene.triggered
    property bool rtl: false
    property bool startTop: false

    markers: scene.rtl ? {
        horizontal: "#0000FF",
        horizontal_item: "#FF00FF",
        horizontal_button: "#00FFFF"
    } : {
        horizontal: "#0000FF",
        horizontal_item: "#FF00FF",
        horizontal_button: "#00FFFF",
        vertical: "#FF0000",
        vertical_item: "#FFFF00",
        vertical_button: "#000000"
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Item {
        height: 96
        width: 240

        HorizontalFloatingToolbar {
            id: horizontalToolbar

            LayoutMirroring.childrenInherit: true
            LayoutMirroring.enabled: scene.rtl
            anchors.alignWhenCentered: false
            anchors.centerIn: parent
            expanded: scene.expanded
            toolbarContainerColor: "#0000FF"

            floatingActionButton: FloatingToolbarFloatingActionButton {
                backgroundColor: "#00FFFF"
            }

            ToolbarItem {
                blockColor: "#FF00FF"
            }

            ToolbarItem {}
        }
    }

    Item {
        height: 184
        visible: !scene.rtl
        width: 240
        y: 96

        VerticalFloatingToolbar {
            id: verticalToolbar

            anchors.alignWhenCentered: false
            anchors.centerIn: parent
            expanded: scene.expanded
            toolbarContainerColor: "#FF0000"

            floatingActionButton: FloatingToolbarFloatingActionButton {
                backgroundColor: "#000000"
            }

            ToolbarItem {
                blockColor: "#FFFF00"
            }

            ToolbarItem {}
        }
    }

    Binding {
        property: "floatingActionButtonPosition"
        target: horizontalToolbar
        value: FloatingToolbarLayout.Start
        when: scene.startTop
    }

    Binding {
        property: "floatingActionButtonPosition"
        target: verticalToolbar
        value: FloatingToolbarLayout.Top
        when: scene.startTop
    }
}
