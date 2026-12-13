// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Material3

// The motion tokens: every curve of Easings moves a dot along a track, all with the
// duration chosen at the top, and the durations of Durations as a table.
Item {
    id: root

    // in the order of the source
    readonly property list<string> easingNames: ["emphasizedAccelerate", "emphasizedDecelerate", "linear", "standard", "standardAccelerate", "standardDecelerate", "legacyDecelerate", "legacyAccelerate", "legacy"]
    readonly property list<string> durationNames: ["short1", "short2", "short3", "short4", "medium1", "medium2", "medium3", "medium4", "long1", "long2", "long3", "long4", "extralong1", "extralong2", "extralong3", "extralong4"]
    readonly property int duration: Durations[durationBox.currentText]

    signal replayRequested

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

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ChoiceBox {
                    id: durationBox

                    objectName: "durationBox"
                    Layout.fillWidth: true
                    model: root.durationNames
                    // long4
                    currentIndex: 11
                }

                Button {
                    objectName: "replayButton"
                    text: qsTr("Replay")
                    onClicked: root.replayRequested()
                }
            }

            Repeater {
                model: root.easingNames

                ColumnLayout {
                    id: entry

                    required property string modelData

                    Layout.fillWidth: true
                    spacing: 2

                    PageText {
                        text: entry.modelData
                    }

                    Rectangle {
                        id: track

                        Layout.fillWidth: true
                        implicitHeight: 12
                        radius: Shapes.full
                        color: root.Theme.dark ? "#404040" : "#d0d0d0"

                        Rectangle {
                            id: dot

                            objectName: entry.modelData + "Dot"
                            width: track.height
                            height: track.height
                            radius: Shapes.full
                            color: root.Theme.dark ? "white" : "black"
                        }

                        NumberAnimation {
                            id: dotAnimation

                            target: dot
                            property: "x"
                            from: 0
                            to: track.width - dot.width
                            duration: root.duration
                            easing.type: Easing.BezierSpline
                            easing.bezierCurve: Easings[entry.modelData]
                        }

                        Connections {
                            function onReplayRequested() {
                                dotAnimation.restart();
                            }

                            target: root
                        }
                    }
                }
            }

            PageText {
                Layout.topMargin: 16
                text: qsTr("Durations in milliseconds")
            }

            // A row for each kind (short, medium, long, extralong), or two rows for each
            // when four columns of the widest cell do not fit the window
            GridLayout {
                id: durations

                // the widest of the cells, each as wide as its longer line
                readonly property real widestCell: {
                    let widest = 0;
                    for (let i = 0; i < durationCells.count; ++i)
                        widest = Math.max(widest, durationCells.itemAt(i)?.implicitWidth ?? 0);
                    return widest;
                }

                Layout.fillWidth: true
                columns: durations.width >= 4 * durations.widestCell + 3 * durations.columnSpacing ? 4 : 2
                columnSpacing: 24
                rowSpacing: 4

                Repeater {
                    id: durationCells

                    model: root.durationNames

                    PageText {
                        required property string modelData

                        Layout.fillWidth: true
                        font: Theme.textTheme.bodyMedium.font
                        text: modelData + "\n" + Durations[modelData]
                    }
                }
            }
        }
    }
}
