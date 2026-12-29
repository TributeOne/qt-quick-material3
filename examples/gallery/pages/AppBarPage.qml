// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// AppBar: a title alone, the back and close buttons, one, two and many actions,
// text buttons as actions, a centered and a start title, and a bar over a list that is
// scrolled under while the list is scrolled. SliverAppBar: the bars that follow their list,
// medium, large, with a flexible space and floating with a snap. The leading buttons are set by the page, not
// implied from a route; the gallery's header shows the automatic one. The platform chosen on the start page decides where the title stands and which back
// icon is shown. The sections and their texts are the same in the counter gallery.
Item {
    id: root

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 8

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Title only")
            }

            AppBar {
                objectName: "titleOnlyBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("Title")
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Back button")
            }

            AppBar {
                objectName: "backButtonBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("Details")

                leading: BackButton {}
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Close button")
            }

            AppBar {
                objectName: "closeButtonBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("Edit")

                leading: CloseButton {}
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("One action")
            }

            AppBar {
                objectName: "oneActionBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("Album")
                leading: BackButton {}

                IconButton {
                    tooltip: qsTr("Settings")
                    icon.name: "settings"
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Two actions")
            }

            AppBar {
                objectName: "twoActionsBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("Album")
                leading: BackButton {}

                IconButton {
                    tooltip: qsTr("Bookmark")
                    icon.name: "bookmark_border"
                }

                PopupMenuButton {
                    tooltip: qsTr("More")
                    icon.name: "more_vert"

                    MenuItem {
                        text: qsTr("Rename")
                    }

                    MenuItem {
                        text: qsTr("Delete")
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Many actions")
            }

            AppBar {
                objectName: "manyActionsBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("A long album title that does not fit")
                leading: BackButton {}

                IconButton {
                    tooltip: qsTr("Play")
                    icon.name: "play_arrow"
                }

                IconButton {
                    tooltip: qsTr("Shuffle")
                    icon.name: "shuffle"
                }

                IconButton {
                    tooltip: qsTr("Add to queue")
                    icon.name: "queue_music"
                }

                IconButton {
                    tooltip: qsTr("Add to playlist")
                    icon.name: "playlist_add"
                }

                IconButton {
                    tooltip: qsTr("Info")
                    icon.name: "info_outline"
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Text actions")
            }

            AppBar {
                objectName: "textActionsBar"
                Layout.fillWidth: true
                primary: false
                automaticallyImplyLeading: false
                title: qsTr("Edit lyrics")

                TextButton {
                    text: qsTr("Cancel")
                }

                TextButton {
                    text: qsTr("Save")
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Centred title")
            }

            AppBar {
                objectName: "centredTitleBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("Centred")
                centerTitle: true
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Start title")
            }

            AppBar {
                objectName: "startTitleBar"
                Layout.fillWidth: true
                primary: false
                title: qsTr("Start")
                centerTitle: false
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Scrolled under")
            }

            // the bar over its list, 240 high together
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 240
                clip: true

                AppBar {
                    id: scrolledUnderBar

                    objectName: "scrolledUnderBar"
                    width: parent.width
                    primary: false
                    title: qsTr("Scroll the list")
                    scrollTarget: rowList
                }

                ListView {
                    id: rowList

                    objectName: "scrolledUnderList"
                    anchors.top: scrolledUnderBar.bottom
                    anchors.bottom: parent.bottom
                    width: parent.width
                    // the window's lower inset, which a ListView of the source without a
                    // padding adds wherever it is (flutter 3.47.9: widgets/
                    // scroll_view.dart:902-925)
                    bottomMargin: root.Window.contentItem ? root.Window.contentItem.SafeArea.margins.bottom : 0
                    clip: true
                    model: 30
                    delegate: ListTile {
                        required property int index

                        width: ListView.view.width
                        title: qsTr("Row %1").arg(index + 1)
                        // a row without a tap, as the counter gallery's
                        interactive: false
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Medium")
            }

            SliverPage {
                bar.objectName: "mediumBar"
                list.objectName: "mediumList"
                bar.title: qsTr("Songs")
                bar.variant: SliverAppBar.Medium
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Large")
            }

            SliverPage {
                bar.objectName: "largeBar"
                list.objectName: "largeList"
                bar.title: qsTr("Songs")
                bar.variant: SliverAppBar.Large
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Flexible space")
            }

            SliverPage {
                bar.objectName: "flexibleSpaceBar"
                list.objectName: "flexibleSpaceList"
                bar.expandedHeight: 200
                bar.flexibleSpace: space
                bar.pinned: true
                bar.stretch: true
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                text: qsTr("Floating and snapping")
            }

            SliverPage {
                bar.objectName: "floatingBar"
                list.objectName: "floatingList"
                bar.floating: true
                bar.snap: true
                bar.title: qsTr("Songs")
            }
        }
    }

    // the flexible space of the bar of its section, which makes it its own
    FlexibleSpaceBar {
        id: space

        title: qsTr("Album")

        background: Rectangle {
            color: root.Theme.colorScheme.tertiaryContainer

            // a line at its middle, which goes up more slowly than the list
            Rectangle {
                anchors.centerIn: parent
                width: parent.width
                height: 20
                color: root.Theme.colorScheme.tertiary
            }
        }
    }

    // a list under a bar that follows it, 320 high together
    component SliverPage: Item {
        id: page

        property alias bar: pageBar
        property alias list: pageList

        Layout.fillWidth: true
        Layout.preferredHeight: 320
        clip: true

        ListView {
            id: pageList

            anchors.fill: parent
            bottomMargin: root.Window.contentItem ? root.Window.contentItem.SafeArea.margins.bottom : 0
            model: 30
            delegate: ListTile {
                required property int index

                width: ListView.view.width
                title: qsTr("Row %1").arg(index + 1)
                interactive: false
            }
        }

        SliverAppBar {
            id: pageBar

            primary: false
            scrollTarget: pageList
        }
    }
}
