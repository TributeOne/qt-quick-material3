// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// NavigationBar: the three label behaviors, a bar with a disabled destination, and a bar at
// the window's lower edge, which keeps its destinations out of the window's insets. The page
// scrolls under that bar and ends with room for it, its height with the inset. Below each
// bar in a section a line names the chosen destination. The bars in the sections are not at
// that edge: primary is false. The sections and their texts are the same in the counter
// gallery.
Item {
    id: root

    // The line below a bar: the index of its chosen destination, counted from 1
    component ChosenText: PageText {
        required property NavigationBar bar

        Layout.leftMargin: 16
        text: qsTr("Chosen: %1 of %2").arg(bar.currentIndex + 1).arg(bar.count)
    }

    component Heading: SectionTitle {
        Layout.leftMargin: 16
        Layout.rightMargin: 16
    }

    // A bar of three destinations in a section
    component SectionBar: NavigationBar {
        id: sectionBar

        property bool searchEnabled: true

        Layout.fillWidth: true
        primary: false

        NavigationDestination {
            text: qsTr("Songs")
            icon.name: "library_music"
        }

        NavigationDestination {
            text: qsTr("Search")
            icon.name: "search"
            selectedIcon: "manage_search"
            enabled: sectionBar.searchEnabled
        }

        NavigationDestination {
            text: qsTr("Queue")
            icon.name: "queue_music"
        }
    }

    // It scrolls under the bar at the lower edge; its last section can come out above the bar
    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        bottomMargin: lowerBar.height
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 8

            Heading {
                text: qsTr("Labels shown")
            }

            SectionBar {
                id: shown

                objectName: "shownBar"
            }

            ChosenText {
                bar: shown
            }

            Heading {
                text: qsTr("The chosen label only")
            }

            SectionBar {
                id: chosenOnly

                objectName: "chosenOnlyBar"
                labelBehavior: NavigationBar.OnlyShowSelected
            }

            ChosenText {
                bar: chosenOnly
            }

            Heading {
                text: qsTr("No labels")
            }

            SectionBar {
                id: hidden

                objectName: "hiddenBar"
                labelBehavior: NavigationBar.AlwaysHide
            }

            ChosenText {
                bar: hidden
            }

            Heading {
                text: qsTr("A disabled destination")
            }

            SectionBar {
                id: disabled

                objectName: "disabledBar"
                searchEnabled: false
            }

            ChosenText {
                bar: disabled
            }

            Heading {
                text: qsTr("At the window's lower edge")
            }

            PageText {
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("The bar below this page reaches under the home indicator.")
                wrapMode: Text.Wrap
            }
        }
    }

    NavigationBar {
        id: lowerBar

        objectName: "lowerBar"
        // from edge to edge of the window; the page lies between the insets (GalleryRoute.qml)
        anchors.bottom: parent.bottom
        x: root.Window.contentItem ? -root.Window.contentItem.SafeArea.margins.left : 0
        width: parent.width + (root.Window.contentItem ? root.Window.contentItem.SafeArea.margins.left + root.Window.contentItem.SafeArea.margins.right : 0)

        NavigationDestination {
            text: qsTr("Songs")
            icon.name: "library_music"
        }

        NavigationDestination {
            text: qsTr("Search")
            icon.name: "search"
            selectedIcon: "manage_search"
        }

        NavigationDestination {
            text: qsTr("Queue")
            icon.name: "queue_music"
        }
    }
}
