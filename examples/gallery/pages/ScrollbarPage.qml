// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Layouts
import Material3

// ScrollBar and ScrollIndicator: lists that show where they are, and are moved by it: while they
// move, always, with a track, sideways, and shown only.
Item {
    id: root

    // Lines of text in the height a list gets on this page, with a frame around them
    component Rows: ListView {
        id: rows

        Layout.fillWidth: true
        Layout.preferredHeight: 160
        clip: true
        model: 40
        delegate: PageText {
            required property int index

            width: ListView.view.width
            leftPadding: 16
            text: qsTr("Row %1").arg(index + 1)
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
            objectName: "scrollBarList"

            ScrollBar.vertical: ScrollBar {}
        }

        PageText {
            text: qsTr("always, with a track")
        }

        Rows {
            objectName: "trackList"

            ScrollBar.vertical: ScrollBar {
                policy: ScrollBar.AlwaysOn
                trackVisibility: true
            }
        }

        PageText {
            text: qsTr("shown only")
        }

        Rows {
            objectName: "indicatorList"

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
            }

            ScrollBar.horizontal: ScrollBar {}
        }
    }
}
