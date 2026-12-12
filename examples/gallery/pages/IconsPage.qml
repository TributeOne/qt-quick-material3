// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// Every icon of the fonts with its name, filtered by the text in the field. The grid makes
// only the items it shows; the field and the size are its header.
Item {
    id: root

    // the text of the search field and the value of the size slider, both in the grid's
    // header
    property string searchText: ""
    property int iconSize: 24
    readonly property list<string> names: root.namesContaining(root.searchText)

    // Returns var, not list<string>: with that return type Qt 6.11 turns an empty array
    // into a list of one empty string.
    function namesContaining(text: string): var {
        const wanted = text.trim().toLowerCase().replace(/ /g, "_");
        if (wanted === "")
            return IconData.names;
        return IconData.names.filter(name => name.includes(wanted));
    }

    GridView {
        id: grid

        objectName: "iconGrid"
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        clip: true
        // as many columns of at least 88 as fit, sharing the width
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / 88)))
        cellHeight: 96
        model: root.names

        // The search and the size scroll away with the grid, as the other pages scroll
        // as a whole: on a low window the grid keeps its room
        header: ColumnLayout {
            width: grid.width
            spacing: 12

            TextField {
                objectName: "searchField"
                Layout.fillWidth: true
                Layout.topMargin: 16
                placeholderText: qsTr("Search by name")
                inputMethodHints: Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                onTextChanged: root.searchText = text
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                PageText {
                    text: qsTr("Size")
                }

                Slider {
                    objectName: "sizeSlider"
                    Layout.fillWidth: true
                    from: 18
                    to: 48
                    stepSize: 1
                    snapMode: Slider.SnapAlways
                    value: root.iconSize
                    onMoved: root.iconSize = value
                }

                PageText {
                    objectName: "sizeValue"
                    text: root.iconSize
                }
            }

            PageText {
                objectName: "countValue"
                Layout.bottomMargin: 12
                text: qsTr("%1 of %2 icons").arg(root.names.length).arg(IconData.names.length)
            }
        }

        footer: Item {
            width: grid.width
            height: 16
        }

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
                size: root.iconSize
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
