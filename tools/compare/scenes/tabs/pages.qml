// SPDX-License-Identifier: BSD-3-Clause

// A bar and its pages under a finger halfway between the first two tabs: the indicator and the
// colors of the labels are between them too. The parts are the lines of the tabs and of the two
// pages.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    component Line: Item {
        property alias text: label.text
        readonly property alias label: label

        Label {
            id: label

            x: 60
            y: 16
        }
    }

    parts: ({
            container: surface(bar),
            label_0: text(artists.labelItem),
            label_1: text(albums.labelItem),
            page_0: text(first.label),
            page_1: text(second.label)
        })

    Component.onCompleted: {
        bar.strip.ensurePolished();
        view.ensurePolished();
        view.dragging = true;
        view.flickable.contentX = scene.width / 2;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    TabBar {
        id: bar

        width: scene.width

        TabButton {
            id: artists

            text: "Artists"
        }

        TabButton {
            id: albums

            text: "Albums"
        }

        TabButton {
            text: "Tracks"
        }
    }

    TabBarView {
        id: view

        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: bar.bottom
        bar: bar

        Line {
            id: first

            // in the half of its page that is seen
            label.x: 240
            text: "One"
        }

        Line {
            id: second

            text: "Two"
        }

        Line {
            text: "Three"
        }
    }
}
