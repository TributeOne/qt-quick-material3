// SPDX-License-Identifier: BSD-3-Clause
import QtQuick
import QtQuick.Layouts
import Material3

// The values of Theme as this page has them: inherited from the window, where the start
// page sets brightness and platform.
Item {
    id: root

    // in the order of Theme's enumerators
    readonly property list<string> brightnessNames: ["System", "Light", "Dark"]
    readonly property list<string> platformNames: ["Android", "Fuchsia", "IOS", "Linux", "MacOS", "Windows"]

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        GridLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            columns: 2
            columnSpacing: 24
            rowSpacing: 8

            PageText {
                text: "brightness"
            }

            PageText {
                objectName: "brightnessValue"
                text: root.brightnessNames[root.Theme.brightness]
            }

            PageText {
                text: "dark"
            }

            PageText {
                objectName: "darkValue"
                text: root.Theme.dark
            }

            PageText {
                text: "platform"
            }

            PageText {
                objectName: "platformValue"
                text: root.platformNames[root.Theme.platform]
            }

            PageText {
                text: "fontFamily"
            }

            PageText {
                objectName: "fontFamilyValue"
                Layout.fillWidth: true
                text: root.Theme.fontFamily !== "" ? root.Theme.fontFamily : qsTr("(empty: the platform's family)")
                wrapMode: Text.Wrap
            }
        }
    }
}
