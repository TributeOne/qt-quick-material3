// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// The start page: what holds for the whole window, and the list of pages.
Item {
    id: root

    required property list<string> titles

    signal brightnessSelected(brightness: int)
    signal platformSelected(platform: int)
    signal styleVariantSelected(styleVariant: int)
    signal pageSelected(index: int)

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 8

            PageText {
                text: qsTr("Brightness")
            }

            ChoiceBox {
                objectName: "brightnessBox"
                Layout.fillWidth: true
                // in the order of Theme's enumerators
                model: ["System", "Light", "Dark"]
                onActivated: index => root.brightnessSelected(index)
            }

            PageText {
                text: qsTr("Platform")
            }

            ChoiceBox {
                objectName: "platformBox"
                Layout.fillWidth: true
                // in the order of Theme's enumerators
                model: ["Android", "Fuchsia", "IOS", "Linux", "MacOS", "Windows"]
                Component.onCompleted: currentIndex = root.Theme.platform
                onActivated: index => root.platformSelected(index)
            }

            PageText {
                // on two lines, so that the three boxes keep their width in a narrow window
                Layout.maximumWidth: 88
                text: qsTr("Material 3 Expressive")
                wrapMode: Text.WordWrap
            }

            ChoiceBox {
                objectName: "expressiveBox"
                Layout.fillWidth: true
                // in the order of Theme's enumerators: Theme.Material3, the default, and
                // Theme.Material3Expressive
                model: ["Off", "On"]
                onActivated: index => root.styleVariantSelected(index)
            }
        }

        ListView {
            objectName: "pageList"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            // The view keeps a highlight on its current item also when none is to be seen, and
            // grows it at 400 pixels a second when the window gets its size: a dozen pictures
            // after the start of the app in which nothing changes. -1: no animation.
            highlightResizeVelocity: -1
            model: root.titles
            delegate: ItemDelegate {
                id: entry

                required property int index
                required property string modelData

                width: ListView.view.width
                text: modelData
                contentItem: PageText {
                    text: entry.text
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: root.pageSelected(index)
            }
        }
    }
}
