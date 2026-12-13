// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// ScrollBar and ScrollIndicator: lists that show where they are, and are moved by it: while they
// move, always, with a track, sideways, and shown only.
Item {
    id: root

    // The list that scrolled last, for the color of the bar above the page (GalleryRoute.qml):
    // the original's AppBar goes by every list that scrolls up and down below it
    property Flickable scrolledList: null
    property int taps: 0

    // Lines of text in the height a list gets on this page, with a frame around them. A tap on
    // one is counted, so that a tap beside the bar is seen.
    component Rows: ListView {
        id: rows

        signal rowTapped

        Layout.fillWidth: true
        Layout.preferredHeight: 160
        clip: true
        model: 40
        delegate: PageText {
            required property int index

            width: ListView.view.width
            leftPadding: 16
            text: qsTr("Row %1").arg(index + 1)

            TapHandler {
                onTapped: rows.rowTapped()
            }
        }

        Outline {
            parent: rows // the list's own children scroll
            anchors.fill: parent
            color: rows.Theme.colorScheme.outlineVariant
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        PageText {
            text: qsTr("while it moves")
        }

        Rows {
            id: scrollBarList

            objectName: "scrollBarList"
            onContentYChanged: root.scrolledList = scrollBarList
            onRowTapped: ++root.taps

            ScrollBar.vertical: ScrollBar {}
        }

        PageText {
            text: qsTr("always, with a track")
        }

        Rows {
            id: trackList

            objectName: "trackList"
            onContentYChanged: root.scrolledList = trackList
            onRowTapped: ++root.taps

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AlwaysOn
                trackVisibility: true
            }
        }

        PageText {
            text: qsTr("shown only")
        }

        Rows {
            id: indicatorList

            objectName: "indicatorList"
            onContentYChanged: root.scrolledList = indicatorList
            onRowTapped: ++root.taps

            ScrollIndicator.vertical: ScrollIndicator {}
        }

        PageText {
            text: qsTr("sideways")
        }

        Rows {
            objectName: "horizontalList"
            Layout.preferredHeight: 56
            orientation: ListView.Horizontal
            delegate: PageText {
                required property int index

                width: 80
                leftPadding: 16
                topPadding: 8
                text: qsTr("Row %1").arg(index + 1)

                TapHandler {
                    onTapped: ++root.taps
                }
            }

            ScrollBar.horizontal: ScrollBar {}
        }

        PageText {
            objectName: "taps"
            text: qsTr("Taps on rows: %1").arg(root.taps)
        }
    }
}
