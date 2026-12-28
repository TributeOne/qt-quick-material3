// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// ExpansionPanelList: panels of which any number is open, with a row in each body that
// removes its panel; a list with radio, where one panel is open at a time, the first of them
// from the start; and a list whose panels take the tap on the whole header and whose colors,
// gaps and duration are the page's own.
Item {
    id: root

    Flickable {
        anchors.fill: parent
        contentHeight: content.implicitHeight + 32
        clip: true

        ColumnLayout {
            id: content

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 16
            spacing: 0

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 0
                text: qsTr("Any number open")
            }

            ExpansionPanelList {
                objectName: "panels"
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 8

                Repeater {
                    id: panels

                    model: ListModel {
                        id: rows

                        ListElement {
                            title: "Panel 1"
                        }

                        ListElement {
                            title: "Panel 2"
                        }

                        ListElement {
                            title: "Panel 3"
                        }

                        ListElement {
                            title: "Panel 4"
                        }
                    }

                    ExpansionPanel {
                        id: panel

                        required property string title
                        required property int index

                        header: ListTile {
                            interactive: false
                            title: panel.title
                        }
                        body: ListTile {
                            title: qsTr("Remove this panel")
                            subtitle: qsTr("The panels below move up")
                            onClicked: rows.remove(panel.index)

                            trailing: Icon {
                                name: "delete"
                            }
                        }
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 24
                text: qsTr("One open at a time")
            }

            ExpansionPanelList {
                objectName: "radioPanels"
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 8
                initialOpenPanelValue: 0
                radio: true

                Repeater {
                    model: [qsTr("Small"), qsTr("Medium"), qsTr("Large")]

                    ExpansionPanel {
                        id: size

                        required property string modelData
                        required property int index

                        value: size.index

                        header: ListTile {
                            interactive: false
                            title: size.modelData
                        }
                        body: ListTile {
                            title: qsTr("Inside")
                        }
                    }
                }
            }

            SectionTitle {
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 24
                text: qsTr("The whole header takes the tap")
            }

            ExpansionPanelList {
                id: own

                objectName: "ownPanels"
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.topMargin: 8
                animationDuration: 400
                dividerColor: own.Theme.colorScheme.primary
                elevation: 4
                expandIconColor: own.Theme.colorScheme.primary
                expandedHeaderBottomPadding: 0
                expandedHeaderTopPadding: 0
                materialGapSize: 8

                Repeater {
                    model: [qsTr("Morning"), qsTr("Evening")]

                    ExpansionPanel {
                        id: time

                        required property string modelData

                        backgroundColor: time.Theme.colorScheme.surfaceContainer
                        canTapOnHeader: true

                        header: ListTile {
                            interactive: false
                            title: time.modelData
                        }
                        body: ListTile {
                            title: qsTr("Inside")
                        }
                    }
                }
            }
        }
    }
}
