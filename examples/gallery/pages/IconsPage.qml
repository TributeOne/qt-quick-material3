// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Every icon of the fonts with its name, filtered by the text in the field. The grid makes
// only the items it shows.
Item {
    id: root

    readonly property list<string> names: root.namesContaining(searchField.text)

    // Returns var, not list<string>: with that return type Qt 6.11 turns an empty array
    // into a list of one empty string.
    function namesContaining(text: string): var {
        const wanted = text.trim().toLowerCase().replace(/ /g, "_");
        if (wanted === "")
            return IconData.names;
        return IconData.names.filter(name => name.includes(wanted));
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        TextField {
            id: searchField

            objectName: "searchField"
            Layout.fillWidth: true
            placeholderText: qsTr("Search by name")
            inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            PageText {
                text: qsTr("Size")
            }

            Slider {
                id: sizeSlider

                objectName: "sizeSlider"
                Layout.fillWidth: true
                from: 18
                to: 48
                stepSize: 1
                snapMode: Slider.SnapAlways
                value: 24
            }

            PageText {
                objectName: "sizeValue"
                text: sizeSlider.value
            }
        }

        PageText {
            objectName: "countValue"
            text: qsTr("%1 of %2 icons").arg(root.names.length).arg(IconData.names.length)
        }

        GridView {
            id: grid

            objectName: "iconGrid"
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            // as many columns of at least 88 as fit, sharing the width
            cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 88)))
            cellHeight: 96
            model: root.names

            delegate: Item {
                id: cell

                required property string modelData

                width: grid.cellWidth
                height: grid.cellHeight

                Icon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    // the middle of the room the largest size takes
                    y: (48 - height) / 2
                    name: cell.modelData
                    size: sizeSlider.value
                }

                PageText {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 2
                    anchors.topMargin: 52
                    height: 40
                    text: cell.modelData
                    font.pixelSize: 10
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WrapAnywhere
                    maximumLineCount: 3
                    elide: Text.ElideRight
                }
            }
        }
    }
}
