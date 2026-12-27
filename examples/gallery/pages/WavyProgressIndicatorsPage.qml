// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// LinearWavyProgressIndicator and CircularWavyProgressIndicator, the wavy progress
// indicators of Material 3 Expressive, from Compose Material 3 (docs/decisions/0032, which
// takes from there what the original does not have, as docs/decisions/0025 takes a component
// from Material's Android library): each indeterminate and with a few values, with the value
// of a slider, with a wave that stands, with half the amplitude, thicker and larger. The
// original has no counterpart in the counter gallery.
Item {
    id: root

    readonly property list<real> values: [0, 0.05, 0.25, 0.5, 0.95, 1]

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

            PageText {
                text: qsTr("the value of the slider")
            }

            Slider {
                id: slider

                objectName: "valueSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Value")
                value: 0.4
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("linear, with the value of the slider")
            }

            LinearWavyProgressIndicator {
                objectName: "linearSliderValue"
                Layout.fillWidth: true
                value: slider.value
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("linear, indeterminate")
            }

            LinearWavyProgressIndicator {
                objectName: "linearIndeterminate"
                Layout.fillWidth: true
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("linear, with a value: 0, 0.05, 0.25, 0.5, 0.95, 1")
            }

            Repeater {
                model: root.values

                LinearWavyProgressIndicator {
                    required property real modelData

                    objectName: "linear" + modelData * 100
                    value: modelData
                }
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("linear, a wave that stands")
            }

            LinearWavyProgressIndicator {
                objectName: "linearStanding"
                value: 0.6
                waveSpeed: 0
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("linear, half the amplitude")
            }

            LinearWavyProgressIndicator {
                objectName: "linearHalfAmplitude"
                value: 0.6
                amplitude: 0.5
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("linear, 14 high with a stroke of 6 and a track of 8")
            }

            LinearWavyProgressIndicator {
                objectName: "linearThick"
                Layout.preferredHeight: 14
                strokeWidth: 6
                trackStrokeWidth: 8
                value: slider.value
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("circular, with the value of the slider")
            }

            CircularWavyProgressIndicator {
                objectName: "circularSliderValue"
                value: slider.value
            }

            PageText {
                Layout.topMargin: 8
                text: qsTr("circular, indeterminate")
            }

            CircularWavyProgressIndicator {
                objectName: "circularIndeterminate"
                indeterminate: true
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("circular, with a value: 0, 0.05, 0.25, 0.5, 0.95, 1")
            }

            Flow {
                Layout.fillWidth: true
                spacing: 16

                Repeater {
                    model: root.values

                    CircularWavyProgressIndicator {
                        required property real modelData

                        objectName: "circular" + modelData * 100
                        value: modelData
                    }
                }
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("circular: a wave that stands, half the amplitude")
            }

            RowLayout {
                spacing: 16

                CircularWavyProgressIndicator {
                    objectName: "circularStanding"
                    value: 0.6
                    waveSpeed: 0
                }

                CircularWavyProgressIndicator {
                    objectName: "circularHalfAmplitude"
                    value: 0.6
                    amplitude: 0.5
                }
            }

            PageText {
                Layout.topMargin: 8
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: qsTr("circular, 96 by 96: indeterminate, with the value of the slider")
            }

            RowLayout {
                spacing: 16

                CircularWavyProgressIndicator {
                    objectName: "circularLargeIndeterminate"
                    Layout.preferredWidth: 96
                    Layout.preferredHeight: 96
                    indeterminate: true
                }

                CircularWavyProgressIndicator {
                    objectName: "circularLarge"
                    Layout.preferredWidth: 96
                    Layout.preferredHeight: 96
                    value: slider.value
                }
            }
        }
    }
}
