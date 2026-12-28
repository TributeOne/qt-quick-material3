// SPDX-License-Identifier: BSD-3-Clause

// The series search_bar/*: the style's SearchAnchor with Material 3 Expressive, whose view opens
// or closes with the trigger, over a white box, with its bar where the original's side has its
// collapsed one: 160 x 56 at (30, 100). The bar is white and has nothing in it, as there; the
// field of the view has its marker color, set on its background, the pill, and neither buttons
// nor a hint.
//
// In full screen the page is white and the content is a square of 40 at its upper left; docked
// the surface of the suggestions has its marker color and they are 120 high with a square of 40
// in the middle, which shows how they slide in. The squares fade, and are found from half their
// opacity on.
//
// Not compared by these scenes: the opacity of the page and the scrim, and the safe areas, which
// are none.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the view is open at the start
    property bool shown: false
    property bool fullScreen: false
    readonly property SearchBar field: anchor.headerItem as SearchBar

    markers: scene.fullScreen ? {
        field: "#FF00FF",
        content: "#00FFFF"
    } : {
        field: "#FF00FF",
        dropdown: "#00FFFF",
        row: "#FFFF00"
    }

    Component.onCompleted: {
        if (scene.shown)
            anchor.openView();
    }
    onTriggeredChanged: {
        if (scene.shown)
            anchor.closeView();
        else
            anchor.openView();
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    SearchAnchor {
        id: anchor

        isFullScreen: scene.fullScreen
        viewBackgroundColor: scene.fullScreen ? "#ffffff" : scene.markers.dropdown
        viewBuilder: scene.fullScreen ? page : rows
        viewTrailing: [
            Item {}
        ]
        width: 160
        x: 30
        y: 100

        viewLeading: Item {}

        SearchBar {
            backgroundColor: "#ffffff"
            elevation: 0
        }
    }

    Binding {
        property: "color"
        target: scene.field?.background ?? null
        value: scene.markers.field
    }

    // The cursor of the view's field, which has the focus
    Binding {
        property: "opacity"
        target: scene.field?.inputItem ?? null
        value: 0
    }

    Component {
        id: page

        Item {
            Rectangle {
                color: scene.markers.content
                height: 40
                width: 40
            }
        }
    }

    Component {
        id: rows

        Item {
            implicitHeight: 120

            Rectangle {
                color: scene.markers.row
                height: 40
                width: 40
                x: 60
                y: 40
            }
        }
    }
}
