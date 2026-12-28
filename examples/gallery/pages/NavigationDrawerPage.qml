// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// NavigationDrawer: one with a headline, destinations of which one is disabled and a divider,
// and one with a header, a footer and more destinations than there is room for. A line names the
// chosen destination of each. The sections and their texts are the same in the counter gallery.
Item {
    id: root

    property int chosen: 0
    property int longChosen: 0

    // A headline in the list, 28 from the start as in the source's example
    component Headline: Item {
        id: headline

        property alias text: title.text

        // a header has no parent at first
        width: headline.parent ? headline.parent.width : 0
        height: title.height + 26

        Label {
            id: title

            anchors.left: parent.left
            anchors.leftMargin: 28
            y: 16
            font: headline.Theme.textTheme.titleSmall.font
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        SectionTitle {
            text: qsTr("Destinations")
        }

        TextButton {
            objectName: "openButton"
            text: qsTr("Open the menu")
            onClicked: menu.open()
        }

        PageText {
            objectName: "chosen"
            text: qsTr("Chosen: %1 of %2").arg(root.chosen + 1).arg(4)
        }

        SectionTitle {
            text: qsTr("Header, footer and a long list")
        }

        TextButton {
            objectName: "openLongButton"
            text: qsTr("Open the long menu")
            onClicked: longMenu.show()
        }

        PageText {
            objectName: "longChosen"
            text: qsTr("Chosen: %1 of %2").arg(root.longChosen + 1).arg(20)
        }
    }

    NavigationDrawer {
        id: menu

        objectName: "menu"
        selectedIndex: root.chosen
        onDestinationSelected: index => root.chosen = index

        Headline {
            text: qsTr("Library")
        }

        NavigationDrawerDestination {
            text: qsTr("Songs")
            icon.name: "library_music"
        }

        NavigationDrawerDestination {
            text: qsTr("Search")
            icon.name: "search"
            selectedIcon: "manage_search"
        }

        NavigationDrawerDestination {
            text: qsTr("Queue")
            icon.name: "queue_music"
            enabled: false
        }

        Divider {
            width: parent.width
            indent: 28
            endIndent: 28
        }

        NavigationDrawerDestination {
            text: qsTr("Settings")
            icon.name: "settings"
        }
    }

    OnDemand {
        id: longMenu

        sourceComponent: NavigationDrawer {
            id: longDrawer

            objectName: "longMenu"
            enableOpenDragGesture: false
            selectedIndex: root.longChosen
            onDestinationSelected: index => {
                root.longChosen = index;
                longDrawer.close();
            }

            header: Headline {
                text: qsTr("Playlists")
            }

            footer: TextButton {
                text: qsTr("Close")
                onClicked: longDrawer.close()
            }

            Repeater {
                model: 20

                NavigationDrawerDestination {
                    id: playlist

                    required property int modelData

                    text: qsTr("Playlist %1").arg(playlist.modelData + 1)
                    icon.name: "queue_music"
                }
            }
        }
    }
}
