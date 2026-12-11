// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// The visual density and the tap target size of the platform, which the start page sets:
// their values, and what the density makes of the smallest heights controls have.
Item {
    id: root

    // the smallest heights of controls at the standard density
    readonly property list<real> baseHeights: [40, 48, 56, 72, 88]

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
            spacing: 12

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 24
                rowSpacing: 8

                Label {
                    text: "visualDensity"
                }

                Label {
                    objectName: "visualDensityValue"
                    Layout.fillWidth: true
                    text: qsTr("horizontal %1, vertical %2").arg(root.Theme.visualDensity.horizontal).arg(root.Theme.visualDensity.vertical)
                    wrapMode: Text.Wrap
                }

                Label {
                    text: "baseSizeAdjustment"
                }

                Label {
                    objectName: "baseSizeAdjustmentValue"
                    text: root.Theme.visualDensity.baseSizeAdjustment.x + ", " + root.Theme.visualDensity.baseSizeAdjustment.y
                }

                Label {
                    text: "tapTargetSize"
                }

                Label {
                    objectName: "tapTargetSizeValue"
                    text: root.Theme.tapTargetSize === Theme.Padded ? "Padded" : "ShrinkWrap"
                }

                Label {
                    text: "minInteractiveDimension"
                }

                Label {
                    objectName: "minInteractiveDimensionValue"
                    text: root.Theme.minInteractiveDimension
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.topMargin: 16
                text: qsTr("Base heights, and beside each what the density makes of it")
                wrapMode: Text.Wrap
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 16

                Repeater {
                    model: root.baseHeights

                    ColumnLayout {
                        id: entry

                        required property real modelData
                        readonly property real adjustedHeight: root.Theme.visualDensity.adjustedHeight(modelData)

                        spacing: 4

                        RowLayout {
                            Layout.preferredHeight: 88
                            spacing: 4

                            Rectangle {
                                objectName: "base" + entry.modelData
                                Layout.alignment: Qt.AlignBottom
                                implicitWidth: 20
                                implicitHeight: entry.modelData
                                color: entry.Theme.colorScheme.outlineVariant
                            }

                            Rectangle {
                                objectName: "adjusted" + entry.modelData
                                Layout.alignment: Qt.AlignBottom
                                implicitWidth: 20
                                implicitHeight: entry.adjustedHeight
                                color: entry.Theme.colorScheme.primary
                            }
                        }

                        Label {
                            objectName: "heights" + entry.modelData
                            text: entry.modelData + "\n" + entry.adjustedHeight
                        }
                    }
                }
            }
        }
    }
}
