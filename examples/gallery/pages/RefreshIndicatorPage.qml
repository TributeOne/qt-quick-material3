// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import Material3

// RefreshIndicator: a list that loads anew when it is pulled down at its start and let go, or with
// the button. Loading takes two seconds and is counted.
Item {
    id: root

    property int refreshed: 0

    ListView {
        id: list

        anchors.fill: parent
        clip: true
        model: 40

        header: Column {
            width: ListView.view.width
            spacing: 8
            padding: 16

            PageText {
                text: qsTr("Pull the list down and let it go.")
            }

            PageText {
                objectName: "refreshed"
                text: qsTr("Refreshed: %1").arg(root.refreshed)
            }

            OutlinedButton {
                text: qsTr("Refresh")
                onClicked: indicator.show()
            }
        }
        delegate: ListTile {
            required property int index

            width: ListView.view.width
            interactive: false
            title: qsTr("Row %1").arg(index + 1)
        }
    }

    RefreshIndicator {
        id: indicator

        objectName: "indicator"
        anchors.fill: list
        target: list
        onRefresh: loading.start()
    }

    Timer {
        id: loading

        interval: 2000
        onTriggered: {
            ++root.refreshed;
            indicator.finish();
        }
    }
}
