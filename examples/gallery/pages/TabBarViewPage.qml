// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import Material3

// TabBarView: pages below a TabBar that are swiped, a long list in each. A page is made when it is
// needed (TabPage): the one that is shown at once, those beside it while nothing moves, so that a
// swipe brings in a page that is there already.
Item {
    id: root

    component Rows: ListView {
        id: rows

        required property string kind
        required property string icon

        clip: true
        model: 200
        delegate: ListTile {
            required property int index

            width: ListView.view.width
            title: qsTr("%1 %2").arg(rows.kind).arg(index + 1)
            subtitle: qsTr("Supporting text")

            leading: Icon {
                name: rows.icon
            }
        }
    }

    component LatePage: Loader {
        id: page

        required property string kind
        required property string icon

        active: TabPage.needed
        asynchronous: true
        sourceComponent: Rows {
            kind: page.kind
            icon: page.icon
        }
    }

    TabBar {
        id: tabs

        objectName: "tabs"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        TabButton {
            text: qsTr("Artists")
        }

        TabButton {
            text: qsTr("Albums")
        }

        TabButton {
            text: qsTr("Tracks")
        }

        TabButton {
            text: qsTr("Playlists")
        }
    }

    TabBarView {
        objectName: "pages"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: tabs.bottom
        anchors.bottom: parent.bottom
        bar: tabs

        LatePage {
            kind: qsTr("Artist")
            icon: "person"
        }

        LatePage {
            kind: qsTr("Album")
            icon: "album"
        }

        LatePage {
            kind: qsTr("Track")
            icon: "music_note"
        }

        LatePage {
            kind: qsTr("Playlist")
            icon: "queue_music"
        }
    }
}
