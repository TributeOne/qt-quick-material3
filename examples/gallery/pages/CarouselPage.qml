// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// CarouselView: items of one length, items by weights that snap and that buttons go through, a
// round without an end, items that take their own taps, and a vertical one. Only the items that
// are seen exist where there is a model.
Item {
    id: root

    property int taps: 0
    property int lastTapped: 0
    property int marked: 0

    component Tile: Rectangle {
        id: tile

        required property int index

        color: [Theme.colorScheme.primaryContainer, Theme.colorScheme.secondaryContainer, Theme.colorScheme.tertiaryContainer][tile.index % 3]

        Label {
            x: 16
            y: 16
            color: Theme.colorScheme.onSurface
            font: Theme.textTheme.titleMedium.font
            text: qsTr("Item %1").arg(tile.index + 1)
        }
    }

    component Carousel: CarouselView {
        Layout.fillWidth: true
        Layout.preferredHeight: 160
        delegate: Tile {}
        onTapped: index => {
            root.taps++;
            root.lastTapped = index + 1;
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
            spacing: 16

            SectionTitle {
                Layout.topMargin: 0
                text: qsTr("One length, the last one seen at least 60")
            }

            Carousel {
                objectName: "uncontained"
                itemExtent: 220
                shrinkExtent: 60
                model: 1000
            }

            PageText {
                text: qsTr("Taps: %1, the last on item %2").arg(root.taps).arg(root.lastTapped)
            }

            SectionTitle {
                text: qsTr("A large item between two small ones, snapping")
            }

            Carousel {
                id: weighted

                objectName: "weighted"
                flexWeights: [1, 6, 1]
                initialItem: 1
                itemSnapping: true
                model: 10
            }

            Row {
                spacing: 16

                TextButton {
                    text: qsTr("First")
                    onClicked: weighted.animateToItem(0)
                }

                TextButton {
                    text: qsTr("Sixth")
                    onClicked: weighted.animateToItem(5)
                }
            }

            PageText {
                text: qsTr("At the edge: %1").arg(weighted.leadingItem + 1)
            }

            SectionTitle {
                text: qsTr("Four lengths, up to the last item in full")
            }

            Carousel {
                objectName: "weights"
                flexWeights: [4, 3, 2, 1]
                consumeMaxWeight: false
                model: 10
            }

            SectionTitle {
                text: qsTr("Round and round")
            }

            Carousel {
                objectName: "infinite"
                infinite: true
                itemExtent: 180
                itemSnapping: true
                model: 5
            }

            SectionTitle {
                text: qsTr("The items take their own taps")
            }

            Carousel {
                objectName: "own"
                itemExtent: 220
                enableSplash: false
                model: 5
                delegate: Tile {
                    FilledButton {
                        x: 16
                        y: 72
                        text: qsTr("Mark")
                        onClicked: root.marked++
                    }
                }
            }

            PageText {
                text: qsTr("Marked: %1").arg(root.marked)
            }

            SectionTitle {
                text: qsTr("Vertical")
            }

            Carousel {
                objectName: "vertical"
                Layout.preferredHeight: 320
                flexWeights: [1, 3, 1]
                orientation: Qt.Vertical
                model: 8
            }
        }
    }
}
