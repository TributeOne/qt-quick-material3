// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SearchAnchor: a bar whose view suggests fruits by what is typed, a choice of the form of its
// view, full screen or docked; and an icon button that opens a view whose suggestions come half a
// second later. The line below each shows what was chosen or searched.
Item {
    id: root

    readonly property var fruits: ["Apple", "Apricot", "Banana", "Blackberry", "Blueberry", "Cherry", "Fig", "Grape", "Kiwi", "Lemon", "Mango", "Melon", "Orange", "Peach", "Pear", "Pineapple", "Plum", "Raspberry", "Strawberry"]
    property string chosen
    property string chosenLater

    function find(text: string): var {
        return root.fruits.filter(fruit => fruit.toLowerCase().includes(text.toLowerCase()));
    }

    // As an app gives what it has to ask for first
    function findLater(text: string): var {
        return new Promise(resolve => {
            const timer = timerComponent.createObject(root) as Timer;
            timer.triggered.connect(() => {
                resolve(root.find(text));
                timer.destroy();
            });
        });
    }

    component Fruits: ListTile {
        id: tile

        required property string modelData
        required property SearchAnchor anchor

        width: ListView.view?.width ?? 0
        title: tile.modelData
        onClicked: tile.anchor.closeView(tile.modelData)
    }

    Component {
        id: timerComponent

        Timer {
            interval: 500
            running: true
        }
    }

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 16
            spacing: 8

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("With a search bar")
            }

            SearchAnchor {
                id: barAnchor

                objectName: "barAnchor"
                Layout.fillWidth: true
                Layout.maximumWidth: 800
                isFullScreen: fullScreen.checked
                viewHintText: qsTr("Search fruits")
                enterKeyType: Qt.EnterKeySearch
                suggestionsBuilder: text => root.find(text)
                delegate: Fruits {
                    anchor: barAnchor
                }
                onAccepted: barAnchor.closeView()
                onIsOpenChanged: {
                    if (!barAnchor.isOpen)
                        root.chosen = barAnchor.text;
                }
            }

            PageText {
                objectName: "chosen"
                text: qsTr("Search: %1").arg(root.chosen)
            }

            SwitchListTile {
                id: fullScreen

                objectName: "fullScreen"
                Layout.fillWidth: true
                title: qsTr("Full screen")
            }

            SectionTitle {
                text: qsTr("With an icon button, suggestions that come later")
            }

            SearchAnchor {
                id: iconAnchor

                objectName: "iconAnchor"
                isFullScreen: fullScreen.checked
                viewHintText: qsTr("Search fruits")
                enterKeyType: Qt.EnterKeySearch
                suggestionsBuilder: text => root.findLater(text)
                delegate: Fruits {
                    anchor: iconAnchor
                }
                onAccepted: iconAnchor.closeView()
                onIsOpenChanged: {
                    if (!iconAnchor.isOpen)
                        root.chosenLater = iconAnchor.text;
                }

                IconButton {
                    objectName: "iconButton"
                    tooltip: qsTr("Search")
                    icon.name: "search"
                    onClicked: iconAnchor.openView()
                }
            }

            PageText {
                objectName: "chosenLater"
                text: qsTr("Search: %1").arg(root.chosenLater)
            }
        }
    }
}
