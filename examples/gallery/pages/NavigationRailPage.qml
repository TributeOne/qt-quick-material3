// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// NavigationRail: the three label types, the extended rail, which its menu button extends and
// folds, one with leading and trailing and its destinations in the middle, one with a disabled
// destination and one that scrolls. Beside each rail a line names the chosen destination. The
// rails are not at the window's side: primary is false. The sections and their texts are the
// same in the counter gallery.
Flickable {
    id: root

    // A rail of three destinations and the line beside it
    component RailRow: RowLayout {
        id: railRow

        property alias rail: rail
        property alias labelType: rail.labelType
        property bool searchEnabled: true
        property real railHeight: 220

        Layout.leftMargin: 16
        spacing: 16

        NavigationRail {
            id: rail

            Layout.preferredHeight: railRow.railHeight
            primary: false
            backgroundColor: railRow.Theme.colorScheme.surfaceContainer

            NavigationRailDestination {
                text: qsTr("Songs")
                icon.name: "library_music"
            }

            NavigationRailDestination {
                text: qsTr("Search")
                icon.name: "search"
                selectedIcon: "manage_search"
                enabled: railRow.searchEnabled
            }

            NavigationRailDestination {
                text: qsTr("Queue")
                icon.name: "queue_music"
            }
        }

        PageText {
            Layout.alignment: Qt.AlignTop
            text: qsTr("%1 of %2").arg(rail.currentIndex + 1).arg(rail.count)
        }
    }

    component Heading: SectionTitle {
        Layout.leftMargin: 16
        Layout.rightMargin: 16
    }

    contentHeight: content.implicitHeight + 32
    clip: true

    ColumnLayout {
        id: content

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.topMargin: 16
        spacing: 8

        Heading {
            text: qsTr("No labels")
        }

        RailRow {
            objectName: "iconRail"
            railHeight: 160
        }

        Heading {
            text: qsTr("The chosen label only")
        }

        RailRow {
            objectName: "chosenOnlyRail"
            labelType: NavigationRail.Selected
        }

        Heading {
            text: qsTr("Labels shown")
        }

        RailRow {
            objectName: "labelRail"
            labelType: NavigationRail.All
        }

        Heading {
            text: qsTr("Extended by its button")
        }

        RailRow {
            id: extending

            objectName: "extendingRail"
            rail.leading: IconButton {
                icon.name: "menu"
                text: qsTr("Menu")
                onClicked: extending.rail.extended = !extending.rail.extended
            }
        }

        Heading {
            text: qsTr("Leading and trailing")
        }

        RailRow {
            objectName: "slotRail"
            railHeight: 340
            rail.groupAlignment: 0
            rail.trailingAtBottom: true
            rail.leading: FloatingActionButton {
                icon.name: "add"
                text: qsTr("Add")
            }
            rail.trailing: IconButton {
                icon.name: "settings"
                text: qsTr("Settings")
            }
        }

        Heading {
            text: qsTr("A disabled destination")
        }

        RailRow {
            objectName: "disabledRail"
            labelType: NavigationRail.All
            searchEnabled: false
        }

        Heading {
            text: qsTr("A rail that scrolls")
        }

        RailRow {
            objectName: "scrollingRail"
            railHeight: 120
            rail.scrollable: true
        }
    }
}
