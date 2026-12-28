// SPDX-License-Identifier: BSD-3-Clause
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Material3

// Slider. Continuous: one slider with two texts, the value as it follows every move and the
// last value, which an app that seeks in a song would use. Discrete: ten steps with their tick
// marks and a label, which shows above the thumb; a hundred steps, too close for tick marks.
// Disabled: one of each. Secondary track: a place in a song with what is buffered. From right
// to left: the range runs the other way. Range slider: two thumbs with the values as they are
// moved and the last ones; ten steps, where both labels show; disabled; from right to left. The
// page scrolls: a finger that goes up or down on a slider scrolls it.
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
            anchors.margins: 16
            spacing: 0

            SectionTitle {
                text: qsTr("Continuous")
            }

            Slider {
                id: continuous

                property real last: 40

                objectName: "continuousSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Continuous")
                to: 100
                value: 40
                onChangeEnded: continuous.last = continuous.value
            }

            PageText {
                objectName: "everyValue"
                text: qsTr("Every value: %1").arg(Math.round(continuous.value))
            }

            PageText {
                objectName: "lastValue"
                text: qsTr("Last value: %1").arg(Math.round(continuous.last))
            }

            SectionTitle {
                text: qsTr("Discrete")
            }

            PageText {
                text: qsTr("Ten steps")
            }

            Slider {
                id: tenSteps

                objectName: "tenStepsSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Ten steps")
                to: 100
                stepSize: 10
                value: 30
                label: Math.round(tenSteps.value)
            }

            PageText {
                text: qsTr("A hundred steps")
            }

            Slider {
                id: hundredSteps

                objectName: "hundredStepsSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("A hundred steps")
                to: 100
                stepSize: 1
                value: 57
                label: Math.round(hundredSteps.value)
            }

            SectionTitle {
                text: qsTr("Disabled")
            }

            Slider {
                objectName: "disabledSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Disabled")
                to: 100
                value: 40
                enabled: false
            }

            Slider {
                objectName: "disabledStepsSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Disabled, ten steps")
                to: 100
                stepSize: 10
                value: 40
                enabled: false
            }

            SectionTitle {
                text: qsTr("Secondary track")
            }

            Slider {
                objectName: "secondarySlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Secondary track")
                to: 100
                value: 20
                secondaryTrackValue: 70
            }

            SectionTitle {
                text: qsTr("From right to left")
            }

            Slider {
                id: mirrored

                objectName: "mirroredSlider"
                Layout.fillWidth: true
                LayoutMirroring.enabled: true
                Accessible.name: qsTr("From right to left")
                to: 100
                stepSize: 10
                value: 30
                label: Math.round(mirrored.value)
            }

            SectionTitle {
                text: qsTr("Range slider")
            }

            RangeSlider {
                id: range

                property string last: qsTr("%1 to %2").arg(20).arg(70)

                objectName: "rangeSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Range slider")
                to: 100
                first.value: 20
                second.value: 70
                onChangeEnded: range.last = rangeText.values
            }

            PageText {
                id: rangeText

                readonly property string values: qsTr("%1 to %2").arg(Math.round(range.first.value)).arg(Math.round(range.second.value))

                objectName: "everyRange"
                text: qsTr("Every range: %1").arg(rangeText.values)
            }

            PageText {
                objectName: "lastRange"
                text: qsTr("Last range: %1").arg(range.last)
            }

            PageText {
                text: qsTr("Range of ten steps")
            }

            RangeSlider {
                id: rangeSteps

                objectName: "tenStepsRangeSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Range of ten steps")
                to: 100
                stepSize: 10
                first.value: 30
                second.value: 60
                startLabel: Math.round(rangeSteps.first.value)
                endLabel: Math.round(rangeSteps.second.value)
            }

            PageText {
                text: qsTr("Range, disabled")
            }

            RangeSlider {
                objectName: "disabledRangeSlider"
                Layout.fillWidth: true
                Accessible.name: qsTr("Range, disabled")
                to: 100
                stepSize: 10
                first.value: 30
                second.value: 60
                enabled: false
            }

            PageText {
                text: qsTr("Range from right to left")
            }

            RangeSlider {
                id: rangeMirrored

                objectName: "mirroredRangeSlider"
                Layout.fillWidth: true
                LayoutMirroring.enabled: true
                Accessible.name: qsTr("Range from right to left")
                to: 100
                stepSize: 10
                first.value: 10
                second.value: 40
                startLabel: Math.round(rangeMirrored.first.value)
                endLabel: Math.round(rangeMirrored.second.value)
            }
        }
    }
}
