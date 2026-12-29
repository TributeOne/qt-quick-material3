// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// ReorderableListView: rows of different heights with what the platform has, a handle or a long
// press; and a horizontal one whose cards have handles of their own and grow while they are
// dragged.
Item {
    id: root

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: 16
        anchors.bottomMargin: 16
        spacing: 8

        SectionTitle {
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            Layout.topMargin: 0
            text: qsTr("Rows")
        }

        ReorderableListView {
            id: rows

            objectName: "rows"
            Layout.fillWidth: true
            Layout.fillHeight: true

            model: ListModel {
                id: rowModel
            }
            delegate: ListTile {
                id: row

                required property int number

                width: ListView.view.width
                title: qsTr("Item %1").arg(row.number)
                subtitle: row.number % 3 === 0 ? qsTr("With a second line") : ""
                onClicked: {}
            }

            onReorderItem: (oldIndex, newIndex) => rowModel.move(oldIndex, newIndex, 1)
            Component.onCompleted: {
                for (let number = 1; number <= 30; ++number)
                    rowModel.append({
                        number: number
                    });
            }
        }

        SectionTitle {
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            text: qsTr("Own handles")
        }

        ReorderableListView {
            id: cards

            objectName: "cards"
            Layout.fillWidth: true
            implicitHeight: 72
            orientation: ListView.Horizontal
            leftMargin: 16
            rightMargin: 16
            buildDefaultDragHandles: false

            model: ListModel {
                id: cardModel

                ListElement {
                    letter: "A"
                }
                ListElement {
                    letter: "B"
                }
                ListElement {
                    letter: "C"
                }
                ListElement {
                    letter: "D"
                }
                ListElement {
                    letter: "E"
                }
                ListElement {
                    letter: "F"
                }
            }
            delegate: Item {
                id: card

                required property string letter

                width: 112
                height: ListView.view.height

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 4
                    radius: 12
                    color: Theme.colorScheme.secondaryContainer
                }

                Label {
                    x: 20
                    anchors.verticalCenter: parent.verticalCenter
                    text: card.letter
                    color: Theme.colorScheme.onSecondaryContainer
                }

                ReorderableDragStartListener {
                    x: 64
                    width: 48
                    height: parent.height

                    Icon {
                        anchors.centerIn: parent
                        name: "drag_indicator"
                        color: Theme.colorScheme.onSecondaryContainer
                    }
                }
            }
            proxyDecorator: Item {
                property real animation: 0

                scale: 1 + 0.1 * animation
            }

            onReorderItem: (oldIndex, newIndex) => cardModel.move(oldIndex, newIndex, 1)
        }
    }
}
