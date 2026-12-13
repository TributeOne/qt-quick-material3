// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Layouts
import Material3

// Wrap: the same five buttons without a room between the lines, and with one.
Item {
    id: root

    component Buttons: Wrap {
        spacing: 8

        TextButton {
            text: qsTr("Accept")
        }
        TextButton {
            text: qsTr("Search again")
        }
        TextButton {
            text: qsTr("Enter by hand")
        }
        TextButton {
            text: qsTr("Skip")
        }
        TextButton {
            text: qsTr("Open in the browser")
        }
    }

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        PageText {
            text: qsTr("Lines without a spacing")
        }

        Buttons {
            objectName: "closeLines"
            Layout.fillWidth: true
        }

        PageText {
            text: qsTr("Lines 16 apart")
        }

        Buttons {
            objectName: "spacedLines"
            Layout.fillWidth: true
            runSpacing: 16
        }
    }
}
