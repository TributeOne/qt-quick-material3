// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// SimpleDialog: one with options, one with a choice of one by radio buttons, and one with more
// rows than the window has room for.
Item {
    id: root

    property string lastResult: qsTr("none")
    property string sorting: qsTr("Name")

    ColumnLayout {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 16
        spacing: 8

        PageText {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: qsTr("Each button opens a dialog with rows to choose from.")
        }

        TextButton {
            objectName: "optionsButton"
            text: qsTr("Options")
            onClicked: optionsDialog.show()
        }

        TextButton {
            objectName: "radiosButton"
            text: qsTr("Radio buttons")
            onClicked: radiosDialog.show()
        }

        TextButton {
            objectName: "manyButton"
            text: qsTr("Thirty rows")
            onClicked: manyDialog.show()
        }

        PageText {
            objectName: "result"
            text: qsTr("Last result: %1").arg(root.lastResult)
        }
    }

    OnDemand {
        id: optionsDialog

        sourceComponent: SimpleDialog {
            id: optionsDialogPopup

            title: qsTr("Add to")

            Repeater {
                model: [qsTr("Favorites"), qsTr("Night Drive"), qsTr("A list with a name that is long enough to need a second line")]

                SimpleDialogOption {
                    required property string modelData

                    text: modelData
                    onClicked: {
                        root.lastResult = modelData;
                        optionsDialogPopup.close();
                    }
                }
            }
        }
    }

    OnDemand {
        id: radiosDialog

        sourceComponent: SimpleDialog {
            id: radiosDialogPopup

            title: qsTr("Sort by")

            Repeater {
                model: [qsTr("Name"), qsTr("Artist"), qsTr("Date")]

                RadioListTile {
                    required property string modelData

                    title: modelData
                    checkable: false
                    autoExclusive: false
                    checked: root.sorting === modelData
                    onClicked: {
                        root.sorting = modelData;
                        root.lastResult = modelData;
                        radiosDialogPopup.close();
                    }
                }
            }
        }
    }

    OnDemand {
        id: manyDialog

        sourceComponent: SimpleDialog {
            id: manyDialogPopup

            title: qsTr("Choose a row")

            Repeater {
                model: 30

                SimpleDialogOption {
                    required property int index

                    text: qsTr("Row %1").arg(index + 1)
                    onClicked: {
                        root.lastResult = text;
                        manyDialogPopup.close();
                    }
                }
            }
        }
    }
}
